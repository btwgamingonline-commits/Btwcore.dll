#include <string_view>
#include "common.hpp"
#include "resource_update.hpp"
#include "crypto_identity.hpp"
#include <regex>
#include <cstring>
#include <optional>
#ifdef _WIN32
#include <windows.h>
#endif
namespace app {
bool within(const fs::path &parent, const fs::path &child) {
    auto a = fs::absolute(parent).lexically_normal(), b = fs::absolute(child).lexically_normal();
    auto x = a.begin(), y = b.begin();
    for (; x != a.end(); ++x, ++y) {
        if (y == b.end())
            return false;
#ifdef _WIN32
        auto first = x->wstring(), second = y->wstring();
        if (CompareStringOrdinal(first.c_str(), first.size(), second.c_str(), second.size(), TRUE) != CSTR_EQUAL)
            return false;
#else
        if (*x != *y)
            return false;
#endif
    }
    return true;
}
Bytes read(const fs::path &p, uint64_t max) {
    std::ifstream f(p, std::ios::binary | std::ios::ate);
    require(bool(f), "Cannot read: " + utf8(p));
    const auto end = f.tellg();
    require(end >= 0, "Cannot determine file size: " + utf8(p));
    const auto n = static_cast<uint64_t>(end);
    require(n <= max, "File too large: " + utf8(p));
    Bytes b(static_cast<size_t>(n));
    f.seekg(0);
    require(bool(f) && bool(f.read(reinterpret_cast<char *>(b.data()), b.size())), "Cannot read: " + utf8(p));
    return b;
}
void write(const fs::path &p, const Bytes &b) {
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    require(bool(f), "Cannot create: " + utf8(p));
    f.write(reinterpret_cast<const char *>(b.data()), b.size());
    f.flush();
    require(bool(f), "Cannot write: " + utf8(p));
}
void copyStream(std::istream &i, std::ostream &o, uint64_t n) {
    std::array<char, 262144>b;
    while (n) {
        size_t k = static_cast<size_t>(std::min<uint64_t>(n, b.size()));
        require(bool(i.read(b.data(), k)), "Truncated source");
        o.write(b.data(), k);
        require(bool(o), "Cannot write stream");
        n -= k;
    }
}
std::string hashFileProgress(const fs::path &path, Progress progress) {
    const auto size = uint64_t(fs::file_size(path));
    std::ifstream input(path, std::ios::binary);
    require(bool(input), "Cannot read for hashing: " + utf8(path));
    const auto name = path.filename().u8string();
    const auto changed = "File changed while hashing: " + utf8(path);
    Digest hash;
    std::array<unsigned char, 262144> buffer;
    uint64_t done = 0;
    if (progress) progress({"hash-update", name, 0, size});
    while (done < size) {
        const auto count = static_cast<size_t>(std::min<uint64_t>(buffer.size(), size - done));
        require(bool(input.read(reinterpret_cast<char *>(buffer.data()), count)), changed);
        hash.add(buffer.data(), count);
        done += count;
        if (progress) progress({"hash-update", name, done, size});
    }
    require(input.get() == std::char_traits<char>::eof() && input.eof() && !input.bad()
            && fs::file_size(path) == size, changed);
    auto digest = hex(hash.finish());
    if (progress) progress({"hash-update", name, done, size});
    require(fs::file_size(path) == size, changed);
    return digest;
}
static bool reparse(const fs::path &p) {
#ifdef _WIN32
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_REPARSE_POINT);
#else
    return fs::is_symlink(fs::symlink_status(p));
#endif
}
std::string safe(std::string s) {
    std::replace(s.begin(), s.end(), '\\', '/');
    require(!s.empty() && s.size() <= 4096 && s.front() != '/' && s.back() != '/', "Unsafe relative path");
    const std::string_view path(s);
    if (path.find_first_of(":<>\"|?*") != path.npos)
        throw std::runtime_error("Invalid path character");
    for (unsigned char c : path)
        if (c < 32) throw std::runtime_error("Invalid path character");
    auto equalFolded = [](std::string_view stem, std::string_view wanted) {
        if (stem.size() != wanted.size()) return false;
        for (size_t i = 0; i < stem.size(); ++i) {
            const auto c = stem[i];
            if ((c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c) != wanted[i]) return false;
        }
        return true;
    };
    for (size_t start = 0;;) {
        const auto slash = path.find('/', start);
        const auto part = path.substr(start, slash == path.npos ? path.npos : slash - start);
        require(!part.empty() && part.back() != '.' && part.back() != ' ', "Reserved/unsafe path component");
        const auto stem = part.substr(0, part.find('.'));
        const bool serialDevice = stem.size() == 4 && stem[3] >= '1' && stem[3] <= '9'
            && (equalFolded(stem.substr(0, 3), "com") || equalFolded(stem.substr(0, 3), "lpt"));
        require(!serialDevice && !equalFolded(stem, "con") && !equalFolded(stem, "prn")
            && !equalFolded(stem, "aux") && !equalFolded(stem, "nul"), "Reserved/unsafe path component");
        if (slash == path.npos) break;
        start = slash + 1;
    }
    return s;
}
static bool mutablePathNormalized(std::string_view s) {
#ifdef _WIN32
    // Retain the previous UTF-8 conversion/rejection for non-ASCII names.
    if (std::any_of(s.begin(), s.end(), [](unsigned char c){ return c >= 128; }))
        (void)fs::u8path(s.begin(), s.end());
#endif
    const auto slash = s.find_last_of('/');
    const auto start = slash == s.npos ? 0 : slash + 1;
    const auto dot = s.find_last_of('.');
    const auto ext = dot != s.npos && dot > start ? s.substr(dot) : std::string_view{};
    for (auto e : {
                ".exe", ".dll", ".esm", ".esp", ".bsa", ".nif", ".kf", ".dds", ".lua", ".glsl", ".tga"
            })
        if (ext == e)
            return false;
    return s == "btwcore.ini" || s == "settings.cfg" || s == "config/settings.cfg" || s == "config/setting.cfg" || s == "config/input_v3.xml"
           || s == "config/btwmp-client.cfg" || s == "config/tes3mp-client.cfg" || s.rfind("config/saves/", 0) == 0
           || s.rfind("config/cache/", 0) == 0 || s.rfind("config/screenshots/", 0) == 0 || (s.rfind("config/", 0) == 0
                   && (ext == ".tmp" || ext == ".new" || ext == ".log")) || (s.find('/') == std::string::npos && ext == ".log");
}
bool mutablePath(const std::string &raw) {
    return mutablePathNormalized(lower(safe(raw)));
}
fs::path inside(const fs::path &root, const std::string &relative) {
    auto s = safe(relative);
    fs::path p = fs::absolute(root);
    for (const auto &part : fs::u8path(s)) {
        p /= part;
        require(!reparse(p), "Reparse/symlink in game tree: " + relative);
    }
    return p;
}
std::vector<std::string> files(const fs::path &root, bool system) {
    std::vector<std::string> out;
    if (!system)
        require(!reparse(root), "Source root is a link");
    for (auto it = fs::recursive_directory_iterator(root); it != fs::recursive_directory_iterator(); ++it) {
        auto relative = utf8(it->path().lexically_relative(root));
        std::replace(relative.begin(), relative.end(), '\\', '/');
        auto top = lower(relative.substr(0, relative.find('/')));
        if (system && (top == ".btw-meta" || top == "system volume information" || top == "$recycle.bin")) {
            if (it->is_directory())
                it.disable_recursion_pending();
            continue;
        }
        require(!reparse(it->path()), "Link in resources: " + relative);
        safe(relative);
        if (it->is_regular_file())
            out.push_back(relative);
        else
            require(it->is_directory(), "Special file in resources");
    }
    std::sort(out.begin(), out.end());
    return out;
}
static bool sha(const std::string &s) {
    return s.size() == 64 && s.find_first_not_of("0123456789abcdefABCDEF") == std::string::npos;
}
bool releaseClientMatches(const json &r, const json &b) {
    if (r.at("client") == b.at("client")) return true;
    // Only the Android resource SDK sets this in-memory policy. Signature,
    // product, key identity and minimum build checks remain mandatory.
    if (!b.value("androidResourcesOnly",false) || !r.at("client").is_string()) return false;
    const auto &name=r.at("client").get_ref<const std::string &>();
    return name.size()>4 && name.size()<=255 && name==safe(name)
        && name.find('/')==std::string::npos && lower(name.substr(name.size()-4))==".exe";
}
void validateRelease(const json &r, const json &b) {
    require(r.at("build").is_number_unsigned() && r.at("format") == "BTW-PORTABLE-RELEASE-1"
            && r.at("product") == b.at("product") && releaseClientMatches(r,b)
            && r.at("build").get<uint64_t>() >= b.at("minimumBuild").get<uint64_t>(), "Wrong release/product/version");
    auto &list = r.at("files");
    require(list.is_array() && !list.empty() && list.size() <= 1000000, "Release file count");
    std::set<std::string> names;
    bool client = false;
    for (auto &f : list) {
        auto path = f.at("path").get<std::string>();
        // 0.6.0 signed this one preferences file as immutable. Its authenticated
        // base bytes stay signed; 0.7.0 adds an explicit encrypted user overlay.
        const bool legacyCorePreferences = lower(path) == "btwcore.ini" && f.at("mutable") == false;
        require(path == safe(path) && lower(path).rfind(".btw-meta/", 0) != 0 && f.at("size").is_number_unsigned()
                && sha(f.at("sha256")) && f.at("mutable").is_boolean()
                && (f.at("mutable") == mutablePath(path) || legacyCorePreferences)
                && names.insert(lower(path)).second, "Invalid/duplicate release record: " + path);
        if (path == r.at("client"))
            client = true;
    }
    require(client, "Game EXE missing from release");
}
json envelope(const json &j, const std::string &key) {
    std::string payload = j.dump();
    require(payload.size() <= 48 * 1024 * 1024, "Metadata payload too large");
    return json{{"payload", payload}, {"signature", hex(signData(key, bytes(payload)))}};
}
json verified(const json &e, const json &pub) {
    auto payload = e.at("payload").get<std::string>();
    require(payload.size() <= 48 * 1024 * 1024, "Metadata too large");
    btw::PublicKey k{btw::unhex(pub.at("modulus")), btw::unhex(pub.at("exponent"))};
    require(btw::verifySignature(k, bytes(payload), btw::unhex(e.at("signature"))), "Invalid publisher signature");
    return json::parse(payload);
}
static void https(const std::string &s) {
    if (s.empty())
        return;
    require(s.rfind("https://", 0) == 0 && s.size() > 8 && s.find_first_of("\r\n\t#") == std::string::npos
            && s.find('@', 8) == std::string::npos, "A direct HTTPS URL is required");
}
json newProject(const std::string &feed, const std::string &client) {
    https(feed);
    safe(client);
    require(client.find_first_of("/\\") == std::string::npos, "Choose root game EXE");
    auto k = keypair();
    auto root = btw::randomBytes(32);
    SecretScope<Bytes> wipeRoot(root);
    return json{{"format", "BTW-PORTABLE-PUBLISHER-1"}, {"product", hex(btw::randomBytes(16))}, {"publicKey", k.publicKey}, {"privateKey", k.privateKey}, {"zipPassword", hex(btw::randomBytes(32))}, {"feed", feed}, {"client", client},
                {"cryptoScheme", "BTW-KEY-2"}, {"keyEpoch", uint64_t(1)}, {"keyId", hex(btw::sha256(root)).substr(0, 32)}, {"contentRoot", hex(root)}};
}
json bootOf(const json &p, uint64_t min) {
    https(p.at("feed"));
    require(min > 0 && p.at("format") == "BTW-PORTABLE-PUBLISHER-1", "Wrong publisher project");
    validateCryptoIdentity(p);
    require(canonicalHex(p.at("zipPassword"), 64), "Invalid ZIP key");
    json boot{{"format", "BTW-PORTABLE-BOOT-1"}, {"product", p.at("product")}, {"publicKey", p.at("publicKey")}, {"zipPassword", p.at("zipPassword")}, {"feed", p.at("feed")}, {"client", p.at("client")}, {"minimumBuild", min}};
    copyCryptoIdentity(boot, p, true);
    if (p.value("updateChannel", std::string()) == "legacy-drive") {
        https(p.at("legacyVersionUrl")); https(p.at("legacyPackageUrl"));
        boot["updateChannel"] = "legacy-drive";
        boot["legacyVersionUrl"] = p.at("legacyVersionUrl");
        boot["legacyPackageUrl"] = p.at("legacyPackageUrl");
    }
    return boot;
}
std::unique_ptr<std::istream> Source::open()const {
    if (converted)
        return std::make_unique<std::istringstream>(text(*converted), std::ios::binary);
    return std::make_unique<std::ifstream>(path, std::ios::binary);
}
std::vector<Source> scan(const fs::path &root, Progress progress) {
    std::vector<Source> result;
    auto list = files(root);
    uint64_t index = 0;
    for (auto path : list) {
        if (progress) progress({"scan", path, index, list.size()});
        ++index;
        auto low = lower(path);
        auto ext = lower(fs::u8path(path).extension().u8string());
        if (ext == ".log" || low.rfind("config/saves/", 0) == 0 || low.rfind("config/cache/", 0) == 0
                || low.rfind("config/screenshots/", 0) == 0)
            continue;
        require(low.rfind(".btw-meta", 0) != 0 && ext != ".pem" && ext != ".pfx"
                && ext != ".key", "Private/service file in source: " + path);
        auto source = inside(root, path);
        std::shared_ptr<Bytes> converted;
        if (ext == ".cfg" && fs::file_size(source) < 4 * 1024 * 1024) {
            std::string original = text(read(source)), replacement;
            std::istringstream lines(original);
            std::string line;
            std::regex pattern(R"re(^(\s*(?:data|resources|data-local|config)\s*=\s*)([^\r\n]*)(\r?)$)re");
            bool changed = false;
            while (std::getline(lines, line)) {
                std::smatch m;
                if (std::regex_match(line, m, pattern)) {
                    auto value = m[2].str();
                    auto start = value.find_first_not_of(" \t"), end = value.find_last_not_of(" \t\r");
                    if (start != std::string::npos) {
                        value = value.substr(start, end - start + 1);
                        bool quoted = value.size() > 1 && value.front() == '"' && value.back() == '"';
                        auto p = fs::u8path(quoted ? value.substr(1, value.size() - 2) : value);
                        if (p.is_absolute()) {
                            auto rel = p.lexically_normal().lexically_relative(fs::absolute(root).lexically_normal());
                            require(!rel.empty() && *rel.begin() != "..", "Config points outside source: " + path);
                            auto r = "./" + utf8(rel);
                            std::replace(r.begin(), r.end(), '\\', '/');
                            line = m[1].str() + (quoted ? '"' + r + '"' : r) + m[3].str();
                            changed = true;
                        }
                    }
                }
                replacement += line;
                if (!lines.eof())
                    replacement += '\n';
            }
            if (changed)
                converted = std::make_shared<Bytes>(bytes(replacement));
        }
        uint64_t size = converted ? converted->size() : fs::file_size(source);
        std::string hash;
        if (converted) {
            hash = hex(btw::sha256(*converted));
        } else {
            std::ifstream stream(source, std::ios::binary);
            require(bool(stream), "Cannot read: " + utf8(source));
            Digest digest;
            std::array<unsigned char, 262144> buffer;
            uint64_t left = size;
            while (left) {
                auto count = static_cast<size_t>(std::min<uint64_t>(left, buffer.size()));
                require(bool(stream.read(reinterpret_cast<char *>(buffer.data()), count)), "Source changed while scanning: " + path);
                digest.add(buffer.data(), count);
                left -= count;
                if (progress) progress({"scan", path, index - 1, list.size()});
            }
            require(stream.get() == std::char_traits<char>::eof(), "Source grew while scanning: " + path);
            hash = hex(digest.finish());
        }
        result.push_back({json{{"path", path}, {"size", size}, {"sha256", hash}, {"mutable", mutablePath(path)}}, source, converted});
    }
    if (progress) progress({"scan", "", list.size(), list.size()});
    return result;
}
json releaseOf(const json &p, uint64_t build, const std::string &version, const std::vector<Source> &sources) {
    json list = json::array();
    for (auto &f : sources)
        list.push_back(f.record);
    auto r = json{{"format", "BTW-PORTABLE-RELEASE-1"}, {"product", p.at("product")}, {"build", build}, {"version", version}, {"client", p.at("client")}, {"files", list}};
    validateRelease(r, bootOf(p, 1));
    return r;
}
void writeRelease(const fs::path &root, const json &e) {
    auto p = root / ".btw-meta";
    fs::create_directories(p);
    write(p / "release.json", bytes(e.dump()));
}
json readRelease(const fs::path &root, const json &b) {
    auto r = verified(json::parse(read(inside(root, ".btw-meta/release.json"))), b.at("publicKey"));
    validateRelease(r, b);
    return r;
}
void writeTree(const fs::path &root, const std::vector<Source> &source, const json &e, Log log) {
    size_t n = 0;
    for (auto &f : source) {
        auto dest = inside(root, f.record.at("path"));
        fs::create_directories(dest.parent_path());
        require(!fs::exists(dest), "Destination exists");
        auto input = f.open();
        std::ofstream out(dest, std::ios::binary);
        copyStream(*input, out, f.record.at("size"));
        require(input->get() == std::char_traits<char>::eof(), "Source changed during packing");
        if (++n % 500 == 0)
            log("Files copied: " + std::to_string(n));
    }
    writeRelease(root, e);
}
void verifyTree(const fs::path &root, const json &r, Log log) {
    std::set<std::string> known;
    size_t n = 0;
    for (auto &f : r.at("files")) {
        std::string name = f.at("path");
        known.insert(lower(name));
        if (f.at("mutable"))
            continue;
        auto p = inside(root, name);
        require(fs::is_regular_file(p) && fs::file_size(p) == f.at("size").get<uint64_t>()
                && lower(btw::sha256File(p)) == lower(f.at("sha256")), "Modified/missing resource: " + name);
        if (++n % 500 == 0)
            log("Files checked: " + std::to_string(n));
    }
    for (auto &name : files(root, true))
        require(known.count(lower(name)) || mutablePath(name), "Untracked file: " + name);
}
json validateFeed(const json &f, const json &current, const json &b) {
    require(f.at("build").is_number_unsigned() && f.at("baseBuild").is_number_unsigned()
            && f.at("zipSize").is_number_unsigned() && f.at("format") == "BTW-PORTABLE-FEED-1"
            && f.at("product") == b.at("product") && f.at("build").get<uint64_t>() > current.at("build").get<uint64_t>()
            && f.at("zipSize").get<uint64_t>() >= 22 && f.at("zipSize").get<uint64_t>() <= (uint64_t(1) << 40)
            && sha(f.at("zipSha256")), "Invalid update/rollback");
    https(f.at("zipUrl"));
    auto target = verified(f.at("release"), b.at("publicKey"));
    validateRelease(target, b);
    if (b.value("container", std::string()) == "BTWPCK03" || target.value("container", std::string()) == "BTWPCK03")
        matchCryptoIdentity(target, b);
    const auto mapping = f.value("resourceMapping", std::string());
    require(mapping.empty() || mapping == dataFilesMapping, "Unsupported signed update resource mapping");
    if (!mapping.empty()) {
        require(f.at("baseBuild") == 0 || f.at("baseBuild") == current.at("build"),
                "Resource delta ZIP requires the previous signed installed release");
        validateResourceOnlyTarget(current, target);
    }
    require(target.at("build") == f.at("build") && (f.at("baseBuild") == 0
            || f.at("baseBuild") == current.at("build")), "Wrong delta base version; publish a full ZIP");
    return target;
}
void apply(const fs::path &root, const json &current, const json &target, const json &feed, const fs::path &zip,
           const json &boot, Log log) {
    auto signedTarget = validateFeed(feed, current, boot);
    require(target == signedTarget, "Target does not match signed feed");
    require(fs::file_size(zip) == feed.at("zipSize").get<uint64_t>()
            && btw::sha256File(zip) == feed.at("zipSha256"), "Wrong ZIP hash/size");
    std::map<std::string, json> old, next, required;
    for (auto &f : current.at("files"))
        old.emplace(f.at("path"), f);
    for (auto &f : target.at("files")) {
        std::string name = f.at("path");
        next.emplace(name, f);
        auto prev = old.find(name);
        if (feed.at("baseBuild") == 0 || prev == old.end() || prev->second.at("size") != f.at("size")
                || prev->second.at("sha256") != f.at("sha256"))
            required.emplace(name, f);
    }
    Zip archive(zip);
    require(archive.list().size() == required.size(), "Wrong ZIP entry count");
    size_t n = 0;
    for (auto &pair : archive.list()) {
        auto it = required.find(pair.first);
        require(it != required.end() && it->second.at("size").get<uint64_t>() == pair.second.size, "Wrong ZIP contents");
        auto path = inside(root, pair.first);
        bool preserve = it->second.at("mutable") && fs::exists(path);
        if (preserve)
            archive.extract(pair.second, boot.at("zipPassword"), nullptr, it->second.at("sha256"));
        else {
            fs::create_directories(path.parent_path());
            std::ofstream out(path, std::ios::binary | std::ios::trunc);
            require(bool(out), "Cannot replace resource");
            archive.extract(pair.second, boot.at("zipPassword"), &out, it->second.at("sha256"));
            out.flush();
            require(bool(out), "Cannot flush resource");
        }
        if (++n % 500 == 0)
            log("Updated resources: " + std::to_string(n));
    }
    for (auto &pair : old)
        if (!pair.second.at("mutable") && !next.count(pair.first))
            fs::remove(inside(root, pair.first));
    writeRelease(root, feed.at("release"));
    verifyTree(root, target, log);
}
}
