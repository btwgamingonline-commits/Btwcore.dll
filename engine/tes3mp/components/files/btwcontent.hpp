#ifndef OPENMW_FILES_BTWCONTENT_H
#define OPENMW_FILES_BTWCONTENT_H

#include "constrainedfilestream.hpp"

#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace Files
{
    inline constexpr char BtwDataDirectory[] = "/.btw-content/Data Files";

    // Called at startup, before Collections, VFS and networking.
    void mountBtwContent(const std::string& container, const std::string& preparedLauncher);
    bool isBtwDataDirectory(std::string_view path);
    bool isBtwContentPath(std::string_view path);
    const std::map<std::string, std::uint64_t, std::less<>>& btwDataFiles();
    const std::vector<std::string>& btwTopLevelFiles();
    std::string findBtwTopLevelFile(const std::string& name, bool foldCase);

    // Null means the path belongs to the ordinary filesystem. A missing or
    // unauthenticated virtual entry is an error and never falls back to disk.
    IStreamPtr openBtwContent(std::string_view filename, std::uint64_t start = 0,
        std::uint64_t length = UINT64_MAX);
    IStreamPtr openBtwOrDisk(const std::string& filename, std::ios::openmode mode);
}

#endif
