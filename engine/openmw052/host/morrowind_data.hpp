#pragma once

#include <components/misc/strings/algorithm.hpp>

#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace BTW::Online
{
    inline constexpr std::string_view BuiltinScripts = "builtin.omwscripts";

    inline std::filesystem::path ensureMorrowindData(std::vector<std::filesystem::path>& dataDirs,
        const std::filesystem::path& resources, const std::vector<std::string>& content)
    {
        namespace fs = std::filesystem;
        if (std::ranges::none_of(content,
                [](const auto& file) { return Misc::StringUtils::ciEqual(file, "Morrowind.esm"); }))
            return {};

        const auto bundled = (fs::absolute(resources) / "vfs-mw").lexically_normal();
        const auto manifest = bundled / BuiltinScripts;
        if (!fs::is_regular_file(manifest)
            || !fs::is_regular_file(bundled / "scripts/omw/esmfallbacks.lua"))
            throw std::runtime_error("Incomplete OpenMW 0.52 Morrowind scripts in resources/vfs-mw. "
                                     "Install the resources supplied with this client.");

        // Existing BTW installations can have a config from before the vfs-mw
        // split. Keep configured data directories in their original order.
        if (std::ranges::none_of(dataDirs, [&bundled](const auto& path) {
                if (fs::absolute(path).lexically_normal() == bundled)
                    return true;
                std::error_code error;
                return fs::equivalent(path, bundled, error);
            }))
            dataDirs.insert(dataDirs.begin(), bundled);
        return manifest;
    }
}
