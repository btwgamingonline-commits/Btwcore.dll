#pragma once
#include "common.hpp"
#include "container_storage.hpp"
namespace app {
// Conservative Unicode case key for safe relative destination paths; spelling is preserved elsewhere.
std::string plainZipCollisionKey(const std::string &);
// Replacement identity is narrower than the conservative collision key.
bool plainZipPathCaseEquivalent(const std::string &, const std::string &);
struct PlainZipEntry {
    std::string name;
    uint64_t size = 0, packed = 0, dataOffset = 0;
    uint16_t method = 0;
    uint32_t crc = 0;
};
// Unencrypted STORE/raw-DEFLATE ZIP reader. Directory records are validated but
// list() exposes files only. ZIP64 v1 and data descriptors are supported.
class PlainZip {
    struct Impl;
    std::shared_ptr<Impl> p_;
  public:
    explicit PlainZip(const fs::path &);
    explicit PlainZip(std::shared_ptr<ContainerStorage>);
    const std::map<std::string, PlainZipEntry> &list() const;
    uint64_t recordCount() const;
    uint64_t directoryCount() const;
    // Chunks <=64 KiB. Bytes are tentative until extraction returns successfully
    // after size/CRC verification; caller must discard its candidate on failure.
    // Sink/progress exceptions cancel and propagate. Progress: plain-zip,
    // uncompressed bytes done/total for this file. No plaintext disk extraction.
    void extract(const PlainZipEntry &, const std::function<void(const unsigned char *, size_t)> &sink,
                 Progress = {}) const;
};
}
