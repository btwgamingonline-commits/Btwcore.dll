#include "filesystemarchive.hpp"

#include <algorithm>
#include <boost/filesystem.hpp>

#include <components/debug/debuglog.hpp>
#ifdef OPENMW_BTW_CONTAINER
#include <components/files/btwcontent.hpp>
#endif

namespace VFS
{

    FileSystemArchive::FileSystemArchive(const std::string &path)
        : mBuiltIndex(false)
        , mPath(path)
    {

    }

    void FileSystemArchive::listResources(std::map<std::string, File *> &out, char (*normalize_function)(char))
    {
        if (!mBuiltIndex)
        {
            const auto addFile = [&](const std::string& proper, std::string searchable)
            {
                std::transform(searchable.begin(), searchable.end(), searchable.begin(), normalize_function);
                if (!mIndex.emplace(searchable, FileSystemArchiveFile(proper)).second)
                    Log(Debug::Warning) << "Warning: found duplicate file for '" << proper << "', please check your file system for two files with the same name in different cases.";
            };
#ifdef OPENMW_BTW_CONTAINER
            if (Files::isBtwDataDirectory(mPath))
            {
                for (const auto& file : Files::btwDataFiles())
                    addFile(mPath + "/" + file.first, file.first);
            }
            else
#endif
            {
                using Iterator = boost::filesystem::recursive_directory_iterator;
                const std::size_t prefix = mPath.size() +
                    (!mPath.empty() && mPath.back() != '\\' && mPath.back() != '/');
                for (Iterator i(mPath), end; i != end; ++i)
                {
                    if (boost::filesystem::is_directory(*i))
                        continue;
                    const std::string proper = i->path().string();
                    addFile(proper, proper.substr(prefix));
                }
            }

            mBuiltIndex = true;
        }

        for (index::iterator it = mIndex.begin(); it != mIndex.end(); ++it)
        {
            out[it->first] = &it->second;
        }
    }

    bool FileSystemArchive::contains(const std::string& file, char (*normalize_function)(char)) const
    {
        return mIndex.find(file) != mIndex.end();
    }

    std::string FileSystemArchive::getDescription() const
    {
        return std::string{"DIR: "} + mPath;
    }

    // ----------------------------------------------------------------------------------

    FileSystemArchiveFile::FileSystemArchiveFile(const std::string &path)
        : mPath(path)
    {
    }

    Files::IStreamPtr FileSystemArchiveFile::open()
    {
        return Files::openConstrainedFileStream(mPath.c_str());
    }

}
