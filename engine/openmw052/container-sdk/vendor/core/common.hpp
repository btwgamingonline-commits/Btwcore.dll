#pragma once
#include "json.hpp"
#include "btw/crypto.hpp"
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <memory>
#include <optional>
#include <iostream>
#include <sstream>
namespace app {
namespace fs = std::filesystem;
using json = nlohmann::json;
using btw::Bytes;
using btw::Key;
using Log = std::function<void(const std::string &)>;
struct WorkProgress {
    std::string phase, path;
    uint64_t done = 0, total = 0;
};
using Progress = std::function<void(const WorkProgress &)>;
inline void require(bool x, const std::string &s) {
    if (!x)
        throw std::runtime_error(s);
}
inline void require(bool x, const char *s) {
    if (!x) throw std::runtime_error(s);
}
inline Bytes bytes(const std::string &s) {
    return Bytes(s.begin(), s.end());
}
inline std::string text(const Bytes &b) {
    return std::string(b.begin(), b.end());
}
inline std::string hex(const Bytes &b) {
    return btw::hex(b.data(), b.size());
}
inline std::string lower(std::string s) {
    for (char &c : s)
        if (c >= 'A' && c <= 'Z')
            c += 32;
    return s;
}
inline std::string utf8(const fs::path &p) {
    return p.u8string();
}
Bytes read(const fs::path &, uint64_t max = 64 * 1024 * 1024);
void write(const fs::path &, const Bytes &);
void copyStream(std::istream &, std::ostream &, uint64_t);
std::string hashFileProgress(const fs::path &, Progress = {});
bool within(const fs::path &, const fs::path &);
std::string safe(std::string);
bool mutablePath(const std::string &);
fs::path inside(const fs::path &, const std::string &);
std::vector<std::string> files(const fs::path &, bool system = false);
bool releaseClientMatches(const json &, const json &);
void validateRelease(const json &, const json &);
json envelope(const json &, const std::string &);
json verified(const json &, const json &);
json newProject(const std::string &, const std::string &);
json bootOf(const json &, uint64_t);
struct Keys {
    json publicKey;
    std::string privateKey;
};
Keys keypair();
Bytes signData(const std::string &, const Bytes &);
class Digest {
    struct Impl;
    std::unique_ptr<Impl> p;
  public:
    Digest(bool sha1 = false, const Bytes &hmac = {});
    Digest(bool sha1, const Key &hmac);
    ~Digest();
    void add(const unsigned char *, size_t);
    Bytes finish();
};
class Counter {
    struct Impl;
    std::unique_ptr<Impl> p;
  public:
    explicit Counter(const Bytes &);
    ~Counter();
    void xorData(unsigned char *, size_t);
};
Bytes derive(const std::string &, const Bytes &);
struct Source {
    json record;
    fs::path path;
    std::shared_ptr<Bytes> converted;
    std::unique_ptr<std::istream> open()const;
};
std::vector<Source> scan(const fs::path &, Progress = {});
json releaseOf(const json &, uint64_t, const std::string &, const std::vector<Source> &);
void writeTree(const fs::path &, const std::vector<Source> &, const json &, Log);
json readRelease(const fs::path &, const json &);
void verifyTree(const fs::path &, const json &, Log);
void writeRelease(const fs::path &, const json &);
struct Entry {
    std::string name;
    uint64_t size, packed, offset;
};
void zipWrite(const fs::path &, const std::vector<Source> &, const std::string &, Progress = {});
class ContainerStorage;
class Zip {
    std::shared_ptr<ContainerStorage>storage_;
    std::map<std::string, Entry> entries;
    Bytes at(uint64_t, size_t);
    void index();
    void extractImpl(const Entry &, const std::string &, std::ostream *, const std::optional<std::string> &, Progress);
  public:
    explicit Zip(const fs::path &);
    explicit Zip(std::shared_ptr<ContainerStorage>);
    const std::map<std::string, Entry> &list()const {
        return entries;
    } void extract(const Entry &, const std::string &, std::ostream *, const std::string &, Progress = {});
    Bytes readMetadata(const std::string &, const std::string &, uint64_t maximum = 64ull * 1024 * 1024, Progress = {});
};
json validateFeed(const json &, const json &, const json &);
void apply(const fs::path &, const json &, const json &, const json &, const fs::path &, const json &, Log);
std::optional<json> readBinding(const fs::path &);
std::optional<json> readBindingBytes(const Bytes &);
void writeBinding(const fs::path &, const fs::path &, const json &);
void writeBindingBytes(Bytes, const fs::path &, const json &);
void patch(const fs::path &, const fs::path &, const fs::path &, uint64_t, const std::string &, const fs::path &, Log);
}
