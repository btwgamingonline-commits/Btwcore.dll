#include "container_storage.hpp"

#include <limits>
#include <mutex>
#include <stdexcept>
#include <string>

#include <windows.h>

namespace app
{
    namespace
    {
        [[noreturn]] void ioError(const char* operation)
        {
            const auto code = GetLastError();
            throw std::runtime_error(std::string(operation) + " (Windows error " + std::to_string(code) + ")");
        }

        [[noreturn]] void readOnly()
        {
            throw std::runtime_error("The engine mounts BTW containers read-only");
        }

        struct CloseFile
        {
            void operator()(HANDLE file) const noexcept { CloseHandle(file); }
        };

        class WindowsStorage final : public ContainerStorage
        {
        public:
            explicit WindowsStorage(const fs::path& path)
                : mPath(path)
            {
                const auto file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_RANDOM_ACCESS, nullptr);
                if (file == INVALID_HANDLE_VALUE)
                    ioError("Cannot open the BTW container");
                mFile.reset(file);
                if (GetFileType(mFile.get()) != FILE_TYPE_DISK)
                    throw std::runtime_error("A seekable BTW container file is required");
                if (information().dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                    throw std::runtime_error("Expected a BTW container file");
            }

            uint64_t size() const override
            {
                LARGE_INTEGER length{};
                if (!GetFileSizeEx(mFile.get(), &length))
                    ioError("Cannot measure the BTW container");
                return static_cast<uint64_t>(length.QuadPart);
            }

            Bytes read(uint64_t offset, size_t count) const override
            {
                const auto length = size();
                if (offset > length || count > length - offset
                    || offset > static_cast<uint64_t>(std::numeric_limits<LONGLONG>::max()))
                    throw std::runtime_error("The requested range exceeds the BTW container");

                Bytes output(count);
                std::lock_guard<std::mutex> guard(mPosition);
                LARGE_INTEGER position{};
                position.QuadPart = static_cast<LONGLONG>(offset);
                if (!SetFilePointerEx(mFile.get(), position, nullptr, FILE_BEGIN))
                    ioError("Cannot seek in the BTW container");
                size_t total = 0;
                while (total < count)
                {
                    constexpr size_t chunk = 1024 * 1024;
                    const auto request = static_cast<DWORD>(std::min(count - total, chunk));
                    DWORD obtained = 0;
                    if (!ReadFile(mFile.get(), output.data() + total, request, &obtained, nullptr))
                        ioError("Cannot read the BTW container");
                    if (obtained == 0)
                        throw std::runtime_error("The BTW container ended during a range read");
                    total += obtained;
                }
                return output;
            }

            fs::path pathHint() const override { return mPath; }

            std::pair<uint64_t, uint64_t> identity() const override
            {
                const auto info = information();
                return { info.dwVolumeSerialNumber,
                    (static_cast<uint64_t>(info.nFileIndexHigh) << 32) | info.nFileIndexLow };
            }

            void appendState(uint64_t, uint64_t, const Bytes&, const Bytes&) override { readOnly(); }
            void write(uint64_t, const Bytes&) override { readOnly(); }
            void truncate(uint64_t) override { readOnly(); }
            void sync() override { readOnly(); }
            bool regular() const override { return true; }
            uint64_t availableBytes() const override { return 0; }
            void lockPrivateAppend() override { readOnly(); }
            void unlockPrivateAppend() noexcept override {}

        private:
            BY_HANDLE_FILE_INFORMATION information() const
            {
                BY_HANDLE_FILE_INFORMATION info{};
                if (!GetFileInformationByHandle(mFile.get(), &info))
                    ioError("Cannot identify the BTW container file");
                return info;
            }

            const fs::path mPath;
            std::unique_ptr<void, CloseFile> mFile;
            mutable std::mutex mPosition;
        };

        [[noreturn]] void usePaths()
        {
            throw std::runtime_error("Open the Windows BTW container and its paired launcher by path");
        }
    }

    std::shared_ptr<ContainerStorage> openContainerPath(const fs::path& path, bool writable)
    {
        if (writable)
            readOnly();
        return std::make_shared<WindowsStorage>(path);
    }

    std::shared_ptr<ContainerStorage> duplicateContainerFd(int, bool) { usePaths(); }
    std::shared_ptr<ContainerStorage> duplicateContainerFdSeekRead(int) { usePaths(); }
    Bytes readBoundedFd(int, uint64_t) { usePaths(); }
    std::unique_ptr<std::ostream> containerOutputStream(std::shared_ptr<ContainerStorage>) { readOnly(); }
}
