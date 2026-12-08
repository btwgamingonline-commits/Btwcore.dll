#pragma once
#include "common.hpp"

namespace app {
inline constexpr const char *originalVersionUrl = "https://drive.usercontent.google.com/download?id=19zO-QuXOcPq36cgeDZIV4qzQo2IdE-HK&export=download&confirm=t";
inline constexpr const char *originalPackageUrl = "https://drive.usercontent.google.com/download?id=1TPLkM07vvns99UGrPsn3tnfDAOCtonLn&export=download&confirm=t";
inline constexpr const char *driveMetadataName = "_btw_update.json";
std::array<int, 4> numericVersion(std::string);
json withOriginalChannel(json);
Source driveManifestSource(const json &, const json &, uint64_t, bool resourceOnly = false);
json feedFromDriveZip(const fs::path &, const json &, const json &, const std::string &, Progress = {});
}
