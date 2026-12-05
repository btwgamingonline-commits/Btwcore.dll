#include "multidircollection.hpp"

#include <boost/filesystem.hpp>

#include <components/debug/debuglog.hpp>
#ifdef OPENMW_BTW_CONTAINER
#include "btwcontent.hpp"
#endif

namespace Files
{
    struct NameEqual
    {
        bool mStrict;

        NameEqual (bool strict) : mStrict (strict) {}

        bool operator() (const std::string& left, const std::string& right) const
        {
            if (mStrict)
                return left==right;

            std::size_t len = left.length();

            if (len!=right.length())
                return false;

            for (std::size_t i=0; i<len; ++i)
            {
                char l = Misc::StringUtils::toLower (left[i]);
                char r = Misc::StringUtils::toLower (right[i]);

                if (l!=r)
                    return false;
            }

            return true;
        }
    };

    MultiDirCollection::MultiDirCollection(const Files::PathContainer& directories,
        const std::string& extension, bool foldCase)
    : mFiles (NameLess (!foldCase))
    {
        NameEqual equal (!foldCase);

        const auto addFile = [&](const boost::filesystem::path& path)
        {
            if (!equal(extension, path.extension().string()))
                return;
            const auto filename = path.filename().string();
            const auto previous = mFiles.find(filename);
            if (previous != mFiles.end())
                mFiles.erase(previous);
            mFiles.emplace(filename, path);
        };

        for (PathContainer::const_iterator iter = directories.begin();
            iter!=directories.end(); ++iter)
        {
#ifdef OPENMW_BTW_CONTAINER
            if (isBtwDataDirectory(iter->string()))
            {
                for (const auto& entry : btwTopLevelFiles())
                    addFile(*iter / entry);
                continue;
            }
#endif
            if (!boost::filesystem::is_directory(*iter))
            {
                Log(Debug::Info) << "Skipping invalid directory: " << (*iter).string();
                continue;
            }

            for (boost::filesystem::directory_iterator dirIter(*iter);
                    dirIter != boost::filesystem::directory_iterator(); ++dirIter)
            {
                addFile(dirIter->path());
            }
        }
    }

    boost::filesystem::path MultiDirCollection::getPath (const std::string& file) const
    {
        TIter iter = mFiles.find (file);

        if (iter==mFiles.end())
            throw std::runtime_error ("file " + file + " not found");

        return iter->second;
    }

    bool MultiDirCollection::doesExist (const std::string& file) const
    {
        return mFiles.find (file)!=mFiles.end();
    }

    MultiDirCollection::TIter MultiDirCollection::begin() const
    {
        return mFiles.begin();
    }

    MultiDirCollection::TIter MultiDirCollection::end() const
    {
        return mFiles.end();
    }
}
