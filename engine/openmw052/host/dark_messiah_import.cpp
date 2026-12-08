#include "dark_messiah_import.hpp"

#include <components/debug/debuglog.hpp>
#include <components/files/openfile.hpp>
#include <components/misc/darkmessiahdata.hpp>

#ifdef _WIN32
#include <components/misc/windows.hpp>
#include <fstream>
#include <memory>
#endif

namespace BTW::Online
{
    namespace fs = std::filesystem;
    namespace DM = Misc::DarkMessiahData;

#ifdef _WIN32
    namespace
    {
        struct TemporaryInput
        {
            fs::path directory;

            ~TemporaryInput()
            {
                if (!directory.empty())
                {
                    std::error_code error;
                    fs::remove_all(directory, error);
                }
            }
        };

        fs::path morrowindData(std::span<const fs::path> dataDirs, const fs::path& localData)
        {
            if (!localData.empty() && fs::is_regular_file(localData / "Morrowind.bsa"))
                return fs::absolute(localData);
            for (auto it = dataDirs.rbegin(); it != dataDirs.rend(); ++it)
                if (fs::is_regular_file(*it / "Morrowind.bsa"))
                    return fs::absolute(*it);
            return {};
        }

        std::wstring quote(const fs::path& path)
        {
            // A Windows path cannot contain a quote. Escape trailing separators for argv parsing.
            auto value = path.wstring();
            const auto last = value.find_last_not_of(L'\\');
            value.append(last == std::wstring::npos ? value.size() : value.size() - last - 1, L'\\');
            return L'"' + value + L'"';
        }

        bool runImport(const fs::path& importer, const fs::path& source, const fs::path& data, const fs::path& out)
        {
            auto command = quote(importer) + L" --dark-messiah " + quote(source) + L" --morrowind " + quote(data)
                + L" --output " + quote(out) + L" --progress";
            STARTUPINFOW startup{};
            startup.cb = sizeof(startup);
            PROCESS_INFORMATION process{};
            if (!CreateProcessW(importer.c_str(), command.data(), nullptr, nullptr, FALSE, CREATE_NEW_CONSOLE, nullptr,
                    nullptr, &startup, &process))
            {
                Log(Debug::Warning) << "Cannot start the Dark Messiah importer. Windows error " << GetLastError();
                return false;
            }
            CloseHandle(process.hThread);
            const auto waited = WaitForSingleObject(process.hProcess, INFINITE);
            DWORD status = 1;
            GetExitCodeProcess(process.hProcess, &status);
            CloseHandle(process.hProcess);
            if (waited != WAIT_OBJECT_0 || status != 0)
                Log(Debug::Warning) << "Dark Messiah import stopped with exit code " << status;
            return waited == WAIT_OBJECT_0 && status == 0;
        }
    }
#endif

    fs::path darkMessiahData(const fs::path& executableDir, const fs::path& profileDir, const fs::path& userData,
        std::span<const fs::path> dataDirs, const fs::path& localData, const fs::path& packedMorrowind)
    {
        const auto adjacent = executableDir / "mm";
        const auto cached = DM::root(profileDir);
        for (const auto& candidate : { adjacent, cached, DM::root(userData) })
            if (DM::isReadyRoot(candidate))
                return candidate;

#ifdef _WIN32
        if (!fs::is_directory(adjacent / "models"))
            return {};
        const auto importer = executableDir / "brutalmorrowind-import.exe";
        if (!fs::is_regular_file(importer) || !fs::is_regular_file(executableDir / "dm-import/dm_import.py"))
        {
            Log(Debug::Warning) << "Dark Messiah source found in " << (adjacent / "models")
                                << ". The Brutal importer is missing from the installation.";
            return {};
        }
        auto data = morrowindData(dataDirs, localData);
        if (data.empty() && packedMorrowind.empty())
        {
            Log(Debug::Warning) << "Dark Messiah import requires Morrowind.bsa in the installed game data";
            return {};
        }

        // A second client must not remove or rewrite the first importer's work directory.
        const auto lockPath = cached.parent_path() / "dm-import.lock";
        fs::create_directories(lockPath.parent_path());
        HANDLE lock = CreateFileW(lockPath.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS,
            FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
        if (lock == INVALID_HANDLE_VALUE)
        {
            Log(Debug::Warning) << "Could not lock the Dark Messiah import at " << lockPath;
            return {};
        }
        const std::unique_ptr<void, decltype(&CloseHandle)> guard(lock, CloseHandle);
        TemporaryInput input;
        if (data.empty())
        {
            const auto directory = cached.parent_path() / ("import-input-" + std::to_string(GetCurrentProcessId()));
            std::error_code error;
            if (!fs::create_directory(directory, error))
            {
                Log(Debug::Warning) << "Could not open a temporary directory for the Dark Messiah import";
                return {};
            }
            input.directory = directory;
            try
            {
                auto archive = Files::openContentFileStream(packedMorrowind);
                std::ofstream output(directory / "Morrowind.bsa", std::ios::binary);
                output.exceptions(std::ios::badbit | std::ios::failbit);
                output << archive->rdbuf();
                output.close();
            }
            catch (const std::exception& failure)
            {
                Log(Debug::Warning) << "Could not read the packed Morrowind.bsa for the importer: " << failure.what();
                return {};
            }
            data = directory;
        }
        Log(Debug::Info) << "Importing Dark Messiah assets from " << adjacent;
        const bool imported = DM::isReadyRoot(cached) || runImport(importer, adjacent, data, cached);
        if (imported && DM::isReadyRoot(cached))
            return cached;
#else
        (void)dataDirs;
        (void)localData;
        (void)packedMorrowind;
#endif
        return {};
    }
}
