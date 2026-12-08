#pragma once
#include "common.hpp"

namespace app {
inline constexpr const char *dataFilesMapping = "data-files-v1";
inline constexpr const char *resourceManifestName = "_btw_update.json";

inline bool isDataFilesPath(const std::string &raw) {
    const auto name = lower(safe(raw));
    return name.rfind("data files/", 0) == 0 && name.size() > 11;
}
inline std::string resourceZipPath(const std::string &raw) {
    auto name = safe(raw);
    if (lower(name).rfind("btw/", 0) == 0) name.erase(0, 4);
    if (lower(name).rfind("data files/", 0) == 0) name.erase(0, 11);
    // Strip each supported wrapper once. A nested directory named BTW or Data
    // Files remains part of the resource's own path.
    return safe("Data Files/" + safe(name));
}
// Keys are case-folded destination paths; values are exact ZIP entry names.
// The single root manifest is metadata rather than a game resource. Every other
// entry must be consumed and authenticated against the signed target release.
inline std::map<std::string, std::string> resourceZipIndex(const std::map<std::string, Entry> &entries) {
    std::map<std::string, std::string> result;
    for (const auto &entry : entries) {
        if (entry.first == resourceManifestName) continue;
        const auto destination = resourceZipPath(entry.first);
        require(result.emplace(lower(destination), entry.first).second,
                "ZIP paths collide inside Data Files: " + destination);
    }
    return result;
}
inline void validateResourceOnlyTarget(const json &current, const json &target) {
    require(target.value("resourceMapping", std::string()) == dataFilesMapping,
            "Resource update mapping must be included in the signed release");
    std::map<std::string, json> before, after;
    for (const auto &record : current.at("files")) before.emplace(lower(record.at("path")), record);
    for (const auto &record : target.at("files"))
        require(after.emplace(lower(record.at("path")), record).second, "Duplicate resource update destination");
    for (const auto &record : before) {
        const auto found = after.find(record.first);
        require(found != after.end(), "Resource ZIP cannot delete installed files implicitly: " + record.first);
        if (!isDataFilesPath(record.second.at("path")))
            require(found->second == record.second,
                    "Resource ZIP must preserve the installed EXE, DLLs and other files outside Data Files: " + record.first);
    }
    for (const auto &record : after)
        if (!isDataFilesPath(record.second.at("path"))) {
            const auto found = before.find(record.first);
            require(found != before.end() && found->second == record.second,
                    "Resource ZIP cannot add or change files outside Data Files: " + record.first);
        }
}
}
