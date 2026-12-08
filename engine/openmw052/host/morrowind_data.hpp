#pragma once

#include <components/misc/strings/algorithm.hpp>

#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

namespace BTW::Online
{
    inline void ensureMorrowindData(std::vector<std::filesystem::path>& dataDirs,
        const std::filesystem::path& resources, const std::vector<std::string>& content)
    {
        namespace fs = std::filesystem;
        if (std::ranges::none_of(content,
                [](const auto& file) { return Misc::StringUtils::ciEqual(file, "Morrowind.esm"); }))
            return;

        const auto bundled = (fs::absolute(resources) / "vfs-mw").lexically_normal();
        if (!fs::is_regular_file(bundled / "builtin.omwscripts")
            || !fs::is_regular_file(bundled / "scripts/omw/esmfallbacks.lua"))
            throw std::runtime_error("Missing OpenMW 0.52 Morrowind resources in resources/vfs-mw");

        // Existing BTW installations can have a config from before the vfs-mw
        // split. Keep configured data directories in their original order.
        if (std::ranges::none_of(dataDirs, [&bundled](const auto& path) {
                if (fs::absolute(path).lexically_normal() == bundled)
                    return true;
                std::error_code error;
                return fs::equivalent(path, bundled, error);
            }))
            dataDirs.insert(dataDirs.begin(), bundled);
    }
}
