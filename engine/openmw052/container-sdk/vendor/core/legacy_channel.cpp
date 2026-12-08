#include "legacy_channel.hpp"
#include "container.hpp"
#include "resource_update.hpp"
#include <climits>

namespace app {
namespace {
void trimVersion(std::string &value) {
    auto first = value.find_first_not_of(" \t\r\n\v\f");
    if (first == std::string::npos) { value.clear(); return; }
    value = value.substr(first, value.find_last_not_of(" \t\r\n\v\f") - first + 1);
}
}

std::array<int, 4> numericVersion(std::string version) {
    require(version.size() <= 256, "Version text is too long");
    trimVersion(version);
    if (version.rfind("\xef\xbb\xbf", 0) == 0) {
        version.erase(0, 3);
        trimVersion(version);
    }
    std::array<int, 4> result{{-1, -1, -1, -1}};
    size_t start = 0, component = 0;
    while (start <= version.size()) {
        require(component < result.size(), "Version must contain two to four numeric components");
        auto dot = version.find('.', start);
        auto end = dot == std::string::npos ? version.size() : dot;
        require(end > start, "Version components cannot be empty");
        int value = 0;
        for (size_t i = start; i < end; ++i) {
            auto c = static_cast<unsigned char>(version[i]);
            require(c >= '0' && c <= '9', "Version must contain only decimal components");
            int digit = c - '0';
            require(value <= (INT_MAX - digit) / 10, "Version component exceeds Int32.MaxValue");
            value = value * 10 + digit;
        }
        result[component++] = value;
        if (dot == std::string::npos) break;
        start = dot + 1;
    }
    require(component >= 2, "Version must contain two to four numeric components");
    return result;
}

json withOriginalChannel(json project) {
    project["updateChannel"] = "legacy-drive";
    project["legacyVersionUrl"] = originalVersionUrl;
    project["legacyPackageUrl"] = originalPackageUrl;
    return project;
}

Source driveManifestSource(const json &project, const json &signedRelease, uint64_t baseBuild, bool resourceOnly) {
    auto boot = bootOf(project, 1);
    boot["container"] = "BTWPCK03";
    auto target = verified(signedRelease, project.at("publicKey"));
    validateEncryptedRelease(target, boot);
    numericVersion(target.at("version").get<std::string>());
    require(baseBuild < target.at("build").get<uint64_t>(), "ZIP manifest base build must precede its target");
    auto manifest = json{{"format", "BTW-ZIP-UPDATE-1"}, {"product", project.at("product")},
                         {"baseBuild", baseBuild}, {"zipPrefix", resourceOnly ? "" : "BTW/"}, {"release", signedRelease}};
    if (resourceOnly) {
        require(target.value("resourceMapping", std::string()) == dataFilesMapping,
                "Signed resource release is missing Data Files mapping");
        manifest["resourceMapping"] = dataFilesMapping;
    }
    auto data = std::make_shared<Bytes>(bytes(envelope(manifest, project.at("privateKey")).dump()));
    return {json{{"path", driveMetadataName}, {"size", uint64_t(data->size())},
                  {"sha256", hex(btw::sha256(*data))}, {"mutable", false}}, {}, data};
}

json feedFromDriveZip(const fs::path &zipPath, const json &boot, const json &current,
                     const std::string &expectedVersion, Progress progress) {
    const auto expected = numericVersion(expectedVersion);
    require(expected > numericVersion(current.at("version").get<std::string>()),
            "Google Drive update version is not newer than installed version");
    const auto size = uint64_t(fs::file_size(zipPath));
    require(size >= 22 && size <= (uint64_t(1) << 40), "Google Drive ZIP exceeds supported size");
    Zip zip(zipPath);
    require(zip.list().count(driveMetadataName) != 0,
            "ZIP does not contain the publisher-signed _btw_update.json. Publish a resource update using BTWPublisher, "
            "select the previous signed release, and upload the resulting ZIP; renaming an ordinary ZIP does not sign it.");
    auto encoded = zip.readMetadata(driveMetadataName, boot.at("zipPassword").get<std::string>(), 64ull * 1024 * 1024);
    auto manifest = verified(json::parse(encoded), boot.at("publicKey"));
    const auto mapping = manifest.value("resourceMapping", std::string());
    const auto prefix = manifest.value("zipPrefix", std::string());
    require(mapping.empty() || mapping == dataFilesMapping, "Unsupported signed resource update mapping");
    require(manifest.at("format") == "BTW-ZIP-UPDATE-1" && manifest.at("product") == boot.at("product")
            && manifest.at("baseBuild").is_number_unsigned()
            && (mapping.empty() ? prefix == "BTW/" : prefix.empty()),
            "Google Drive ZIP manifest does not match this product or layout");
    auto target = verified(manifest.at("release"), boot.at("publicKey"));
    validateEncryptedRelease(target, boot);
    if (!mapping.empty()) {
        require(manifest.at("baseBuild") == 0 || manifest.at("baseBuild") == current.at("build"),
                "Resource delta ZIP was built for a different installed version");
        validateResourceOnlyTarget(current, target);
    }
    require(numericVersion(target.at("version").get<std::string>()) == expected,
            "Downloaded ZIP version does not match Google Drive version.txt");
    auto zipUrl = boot.value("legacyPackageUrl", std::string(originalPackageUrl));
    require(!zipUrl.empty(), "Google Drive package URL is missing");
    auto feed = json{{"format", "BTW-PORTABLE-FEED-1"}, {"container", "BTWPCK03"},
                     {"product", boot.at("product")}, {"build", target.at("build")},
                     {"baseBuild", manifest.at("baseBuild")}, {"zipUrl", zipUrl},
                     {"zipSize", size}, {"zipSha256", hashFileProgress(zipPath, progress)},
                     {"release", manifest.at("release")}, {"zipPrefix", prefix}, {"embeddedManifest", true}};
    if (!mapping.empty()) feed["resourceMapping"] = mapping;
    validateFeed(feed, current, boot);
    return feed;
}
}
