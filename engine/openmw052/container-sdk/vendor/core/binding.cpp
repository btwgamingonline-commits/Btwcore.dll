#include "common.hpp"
#include "key_protection.hpp"
#include "crypto_identity.hpp"
#include "session_secrets.hpp"
namespace app {
static const std::string magic = "BTWEXE06";
static uint32_t r32(const Bytes &b, size_t at) {
    require(at + 4 <= b.size(), "EXE bounds");
    uint32_t v = 0;
    for (int i = 0; i < 4; i++)
        v |= uint32_t(b[at + i]) << (8 * i);
    return v;
}
static uint64_t r64(const Bytes &b, size_t at) {
    return r32(b, at) | (uint64_t(r32(b, at + 4)) << 32);
}
static void put(Bytes &b, size_t at, uint64_t v, int n) {
    for (int i = 0; i < n; i++)
        b[at + i] = static_cast<unsigned char>(v >> (8 * i));
}
static std::pair<size_t, bool> payloadEnd(const Bytes &b) {
    if (b.size() > 64 && b[0] == 'M' && b[1] == 'Z') {
        size_t pe = r32(b, 60);
        if (pe + 160 < b.size() && r32(b, pe) == 0x4550) {
            size_t optional = pe + 24;
            uint16_t type = b[optional] | (uint16_t(b[optional + 1]) << 8);
            size_t dir = optional + (type == 0x20b ? 112 : 96) + 32;
            if (dir + 8 <= b.size()) {
                uint32_t offset = r32(b, dir), size = r32(b, dir + 4);
                if (offset && size) {
                    require(uint64_t(offset) + size == b.size() && size >= 8, "Invalid terminal PE certificate table");
                    return {offset, true};
                }
            }
        }
    }
    return {b.size(), false};
}
static std::optional<size_t> footerAt(const Bytes &b) {
    auto end = payloadEnd(b);
    for (size_t pad = 0; pad <= 7 && end.first >= 24 + pad; pad++) {
        size_t footer = end.first - pad - 24;
        bool zero = true;
        for (size_t p = end.first - pad; p < end.first; p++)
            if (b[p])
                zero = false;
        if (zero && std::equal(magic.begin(), magic.end(), b.begin() + footer))
            return footer;
    }
    return {};
}
static Bytes executableDigest(const Bytes &image, size_t prefix) {
    require(prefix <= image.size(), "EXE digest bounds");
    Bytes canonical(image.begin(), image.begin() + prefix);
    // Authenticode signing updates these two fields after binding. Canonicalize
    // exactly those bytes; all code, imports, resources, and VM data are bound.
    if (canonical.size() >= 64 && canonical[0] == 'M' && canonical[1] == 'Z') {
        size_t pe = r32(canonical, 60);
        if (pe <= canonical.size() && canonical.size() - pe >= 24 && r32(canonical, pe) == 0x4550) {
            const size_t optional = pe + 24;
            require(optional + 2 <= canonical.size(), "Truncated PE optional header");
            const unsigned type = canonical[optional] | (unsigned(canonical[optional + 1]) << 8);
            require(type == 0x20b || type == 0x10b, "Invalid PE optional header");
            const size_t security = optional + (type == 0x20b ? 112 : 96) + 32;
            require(security + 8 <= canonical.size(), "Truncated PE security directory");
            std::fill(canonical.begin() + optional + 64, canonical.begin() + optional + 68, 0);
            std::fill(canonical.begin() + security, canonical.begin() + security + 8, 0);
        }
    }
    return btw::sha256(canonical);
}
static void requireProtectionTemplate(const Bytes &image, size_t prefix) {
    const auto marker = bytes(protection::templateMarker());
    // Non-PE fixture data is supported for portable format tests only.
    if (image.size() >= 2 && image[0] == 'M' && image[1] == 'Z') {
        require(prefix >= 64 && prefix <= image.size(), "Truncated executable template");
        const auto pe = r32(image, 60);
        require(pe <= prefix && prefix - pe >= 24 && r32(image, pe) == 0x4550, "Invalid executable template");
        require(std::search(image.begin(), image.begin() + prefix, marker.begin(), marker.end()) != image.begin() + prefix,
                "Different protection generation; reissue the client from its private publisher project or repack");
    }
}
std::optional<json> readBinding(const fs::path &exe) {
    return readBindingBytes(read(exe, 64 * 1024 * 1024));
}
std::optional<json> readBindingBytes(const Bytes &b) {
    auto at = footerAt(b);
    if (!at)
        return {};
    size_t p = *at;
    uint64_t prefix = r64(b, p + 8);
    uint32_t count = r32(b, p + 16);
    require(r32(b, p + 20) == 2,
            "Protection 0.6.0 requires repacking the old container and replacing paired EXE + BTW.btw");
    require(count >= 28 && count <= 65536 && prefix <= p
            && count == p - prefix, "Invalid EXE binding footer");
    requireProtectionTemplate(b, static_cast<size_t>(prefix));
    Bytes nonce(b.begin() + prefix, b.begin() + prefix + 12), cipher(b.begin() + prefix + 12, b.begin() + p),
          aad(b.begin() + p, b.begin() + p + 24);
    auto key = protection::capsuleKey(executableDigest(b, static_cast<size_t>(prefix)));
    SecretScope<Key> wipeKey(key);
    Bytes plain;
    try { plain = btw::decryptGcm(key, nonce, cipher, aad); }
    catch (const btw::AuthenticationError &) { throw btw::AuthenticationError("profile-binding"); }
    SecretScope<Bytes> wipePlain(plain);
    auto j = json::parse(plain);
    SecretJsonScope wipeJson(j);
    btw::erase(plain.data(), plain.size());
    btw::erase(key.data(), key.size());
    require(j.at("format") == "BTW-PORTABLE-BOOT-1" && j.at("zipPassword").get_ref<const std::string &>().size() == 64
            && j.at("product").get<std::string>().size() == 32, "Invalid EXE configuration");
    require(safe(j.at("client")).find('/') == std::string::npos, "Invalid game executable path");
    validateCryptoIdentity(j);
    require(canonicalHex(j.at("zipPassword"), 64), "Invalid ZIP key");
    return std::optional<json>(std::move(j));
}
void writeBinding(const fs::path &exe, const fs::path &out, const json &config) {
    writeBindingBytes(read(exe, 64 * 1024 * 1024), out, config);
}
void writeBindingBytes(Bytes b, const fs::path &out, const json &config) {
    require(!fs::exists(out), "Output EXE already exists");
    require(!payloadEnd(b).second, "Bind before Authenticode signing; use unsigned publisher template");
    auto existing = footerAt(b);
    if (existing) {
        const auto prefix = r64(b, *existing + 8);
        const auto count = r32(b, *existing + 16);
        require(r32(b, *existing + 20) == 2 && prefix <= *existing && count >= 28 && count <= 65536
                && count == *existing - prefix, "Invalid existing EXE binding; use the unsigned template from this Publisher");
        requireProtectionTemplate(b, static_cast<size_t>(prefix));
        b.resize(static_cast<size_t>(prefix));
    }
    requireProtectionTemplate(b, b.size());
    validateCryptoIdentity(config);
    auto plain = bytes(config.dump());
    SecretScope<Bytes> wipePlain(plain);
    require(plain.size() < 65000, "EXE config too large");
    Bytes footer(24);
    std::copy(magic.begin(), magic.end(), footer.begin());
    put(footer, 8, b.size(), 8);
    put(footer, 16, plain.size() + 28, 4);
    put(footer, 20, 2, 4);
    auto nonce = btw::randomBytes(12);
    auto key = protection::capsuleKey(executableDigest(b, b.size()));
    SecretScope<Key> wipeKey(key);
    auto cipher = btw::encryptGcm(key, nonce, plain, footer);
    b.insert(b.end(), nonce.begin(), nonce.end());
    b.insert(b.end(), cipher.begin(), cipher.end());
    b.insert(b.end(), footer.begin(), footer.end());
    write(out, b);
    btw::erase(key.data(), key.size());
    btw::erase(plain.data(), plain.size());
    require(readBinding(out) == config, "EXE binding verification failed");
}
static std::string siblingUrl(const std::string &feed, const std::string &name) {
    auto query = feed.find('?');
    require(query == std::string::npos, "Feed URL must not contain a query");
    auto at = feed.find_last_of('/');
    require(at != std::string::npos && at > 7 && at + 1 < feed.size(), "Feed URL must end in a JSON filename");
    return feed.substr(0, at + 1) + name;
}
void patch(const fs::path &project, const fs::path &game, const fs::path &output, uint64_t build,
           const std::string &version, const fs::path &base, Log log) {
    auto p = json::parse(read(project, 65536));
    auto boot = bootOf(p, 1);
    require(!fs::exists(output), "Update output directory already exists");
    require(game.filename().u8string() == p.at("client"), "Game executable name must remain the same");
    auto source = scan(fs::absolute(game).parent_path());
    auto target = releaseOf(p, build, version, source);
    uint64_t baseBuild = 0;
    std::map<std::string, json> old;
    if (!base.empty()) {
        auto prior = verified(json::parse(read(base)), p.at("publicKey"));
        validateRelease(prior, boot);
        baseBuild = prior.at("build");
        require(build > baseBuild, "Build number must increase");
        for (auto &f : prior.at("files"))
            old.emplace(f.at("path"), f);
    }
    std::vector<Source> changed;
    for (auto &f : source) {
        auto it = old.find(f.record.at("path"));
        if (baseBuild == 0 || it == old.end() || it->second.at("size") != f.record.at("size")
                || it->second.at("sha256") != f.record.at("sha256"))
            changed.push_back(f);
    }
    require(!within(fs::absolute(game).parent_path(), output), "Update output must be outside source game folder");
    fs::create_directories(output);
    auto zipName = "resources-" + std::to_string(build) + ".zip";
    auto zip = output / zipName;
    log("ZIP AES-256 STORE; changed files: " + std::to_string(changed.size()));
    zipWrite(zip, changed, p.at("zipPassword"));
    {
        Zip check(zip);
        for (auto &f : changed)
            check.extract(check.list().at(f.record.at("path")), p.at("zipPassword"), nullptr, f.record.at("sha256"));
    }
    auto signedRelease = envelope(target, p.at("privateKey"));
    require(signedRelease.dump().size() <= 64 * 1024 * 1024, "Release metadata exceeds limit");
    auto url = siblingUrl(p.at("feed"), zipName);
    auto feed = json{{"format", "BTW-PORTABLE-FEED-1"}, {"product", p.at("product")}, {"build", build}, {"baseBuild", baseBuild}, {"zipUrl", url}, {"zipSize", uint64_t(fs::file_size(zip))}, {"zipSha256", btw::sha256File(zip)}, {"release", signedRelease}};
    auto signedFeed = envelope(feed, p.at("privateKey"));
    require(signedFeed.dump().size() <= 96 * 1024 * 1024, "Feed metadata exceeds limit");
    std::string feedName = p.at("feed");
    feedName = feedName.substr(feedName.find_last_of('/') + 1);
    safe(feedName);
    write(output / fs::u8path(feedName), bytes(signedFeed.dump()));
    write(output / ("release-" + std::to_string(build) + ".json"), bytes(signedRelease.dump()));
    log("Upload ZIP first: " + url);
    log("Then upload signed JSON: " + p.at("feed").get<std::string>());
}
}
