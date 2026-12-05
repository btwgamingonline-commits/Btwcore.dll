#include "btwcontent.hpp"

#include <algorithm>
#include <array>
#include <exception>
#include <limits>
#include <stdexcept>
#include <vector>

#include <boost/filesystem/fstream.hpp>
#include <btw_container.h>
#include <components/misc/stringops.hpp>

namespace
{
    constexpr std::string_view sDataPrefix = "data files/";
    constexpr std::string_view sVirtualPrefix = "/.btw-content/Data Files/";
    using Context = std::shared_ptr<btw_container>;

    struct Mount
    {
        Context context;
        std::map<std::string, std::uint64_t, std::less<>> files;
        std::vector<std::string> topLevel;
        std::exception_ptr indexFailure;
    };

    std::unique_ptr<Mount> sMount;

    int indexFile(void* user, const char* path, const btw_file_info* info) noexcept
    {
        auto& mount = *static_cast<Mount*>(user);
        const std::string_view name = path;
        if (info->kind != BTW_FILE || name.substr(0, sDataPrefix.size()) != sDataPrefix)
            return 0;

        try
        {
            std::string relative(name.substr(sDataPrefix.size()));
            if (relative.empty() || !mount.files.emplace(relative, info->size).second)
                throw std::runtime_error("Invalid BTW Data Files index");
            if (relative.find('/') == std::string::npos)
                mount.topLevel.push_back(std::move(relative));
        }
        catch (...)
        {
            mount.indexFailure = std::current_exception();
            return 1;
        }
        return 0;
    }

    class BtwReadBuffer final : public std::streambuf
    {
    public:
        BtwReadBuffer(Context context, std::string path, std::uint64_t start, std::uint64_t size)
            : mContext(std::move(context)), mPath(std::move(path)), mStart(start), mSize(size)
        {
            setPosition(0);
        }

    private:
        Context mContext;
        std::string mPath;
        std::uint64_t mStart, mSize, mLoaded = 0;
        std::array<char, 8192> mBuffer;

        std::uint64_t position() const { return mLoaded + (gptr() - eback()); }

        pos_type setPosition(std::uint64_t offset)
        {
            mLoaded = offset;
            setg(mBuffer.data(), mBuffer.data(), mBuffer.data());
            return static_cast<off_type>(offset);
        }

        int_type underflow() override
        {
            if (gptr() != egptr())
                return traits_type::to_int_type(*gptr());
            const auto offset = position();
            if (offset >= mSize)
                return traits_type::eof();

            const auto request = static_cast<std::size_t>(
                std::min<std::uint64_t>(mBuffer.size(), mSize - offset));
            std::size_t obtained = 0;
            if (btw_container_read_at(mContext.get(), mPath.c_str(), mStart + offset,
                    mBuffer.data(), request, &obtained) != BTW_OK)
                throw std::runtime_error(btw_container_last_error());
            if (obtained != request)
                throw std::runtime_error("Truncated authenticated BTW content: " + mPath);

            mLoaded = offset;
            setg(mBuffer.data(), mBuffer.data(), mBuffer.data() + obtained);
            return traits_type::to_int_type(*gptr());
        }

        pos_type seekoff(off_type offset, std::ios_base::seekdir dir, std::ios_base::openmode mode) override
        {
            if (!(mode & std::ios::in) || (mode & std::ios::out))
                return pos_type(off_type(-1));
            off_type base = 0;
            if (dir == std::ios::cur)
                base = static_cast<off_type>(position());
            else if (dir == std::ios::end)
                base = static_cast<off_type>(mSize);
            else if (dir != std::ios::beg)
                return pos_type(off_type(-1));

            if (offset < -base || offset > static_cast<off_type>(mSize) - base)
                return pos_type(off_type(-1));
            const auto destination = static_cast<std::uint64_t>(base + offset);
            const auto loadedSize = static_cast<std::uint64_t>(egptr() - eback());
            if (destination >= mLoaded && destination - mLoaded <= loadedSize)
            {
                setg(eback(), eback() + (destination - mLoaded), egptr());
                return static_cast<off_type>(destination);
            }
            return setPosition(destination);
        }

        pos_type seekpos(pos_type offset, std::ios_base::openmode mode) override
        {
            return seekoff(static_cast<off_type>(offset), std::ios::beg, mode);
        }
    };
}

namespace Files
{
    void mountBtwContent(const std::string& container, const std::string& preparedLauncher)
    {
        if (sMount)
            throw std::logic_error("The BTW container has already been mounted");

        auto mount = std::make_unique<Mount>();
        btw_container* context = nullptr;
        if (btw_container_open_paths(container.c_str(), preparedLauncher.c_str(), 0, &context) != BTW_OK)
            throw std::runtime_error(btw_container_last_error());
        mount->context = Context(context, &btw_container_release);
        if (btw_container_entries(context, &indexFile, mount.get()) != BTW_OK)
        {
            if (mount->indexFailure)
                std::rethrow_exception(mount->indexFailure);
            throw std::runtime_error(btw_container_last_error());
        }
        if (mount->files.empty())
            throw std::runtime_error("No Data Files in the verified BTW container");

        sMount = std::move(mount);
    }

    bool isBtwDataDirectory(std::string_view path)
    {
        return sMount && path == BtwDataDirectory;
    }

    bool isBtwContentPath(std::string_view path)
    {
        return sMount && path.substr(0, sVirtualPrefix.size()) == sVirtualPrefix;
    }

    const std::map<std::string, std::uint64_t, std::less<>>& btwDataFiles()
    {
        return sMount->files;
    }

    std::string findBtwTopLevelFile(const std::string& name, bool foldCase)
    {
        for (const auto& file : sMount->topLevel)
            if (foldCase ? Misc::StringUtils::ciEqual(name, file) : name == file)
                return std::string(sVirtualPrefix) + file;
        return {};
    }

    const std::vector<std::string>& btwTopLevelFiles()
    {
        return sMount->topLevel;
    }

    IStreamPtr openBtwContent(std::string_view filename, std::uint64_t start, std::uint64_t length)
    {
        if (!isBtwContentPath(filename))
            return {};
        const auto relative = filename.substr(sVirtualPrefix.size());
        const auto found = sMount->files.find(relative);
        if (found == sMount->files.end())
            throw std::runtime_error("BTW content file not found: " + std::string(relative));
        if (start > found->second)
            throw std::runtime_error("BTW content range starts after end of file");
        const auto available = found->second - start;
        const auto size = length == UINT64_MAX ? available : length;
        if (size > available || size > std::uint64_t(std::numeric_limits<std::streamoff>::max()))
            throw std::runtime_error("BTW content range exceeds file size");

        auto stream = std::make_shared<ConstrainedFileStream>(std::make_unique<BtwReadBuffer>(
            sMount->context, std::string(sDataPrefix) + found->first, start, size));
        stream->exceptions(std::ios::badbit);
        return stream;
    }

    IStreamPtr openBtwOrDisk(const std::string& filename, std::ios::openmode mode)
    {
        if (auto stream = openBtwContent(filename))
            return stream;
        return std::make_shared<boost::filesystem::ifstream>(boost::filesystem::path(filename), mode);
    }
}
