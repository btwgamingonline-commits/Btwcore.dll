#pragma once
#include "common.hpp"
#include "fast_index.hpp"
#include "container_storage.hpp"
#include "session_secrets.hpp"
#include "secret_memory.hpp"
#include <unordered_map>
#include <list>
#include <mutex>

namespace app {
class ResourceZipInstaller;
constexpr uint32_t packChunk = 262144;
Key contentKey(const json &boot);
json encryptedRelease(const json &project, uint64_t build, const std::string &version,
                      std::vector<Source> &source, Progress = {});
void validateEncryptedRelease(const json &, const json &);

class Container {
    struct Block {
        uint64_t offset, size, file, local;
        std::string hash;
        bool resourceOverlay = false;
        const unsigned char *fastHash = nullptr;
    };
    struct File {
        uint64_t size;
        size_t firstBlock, recordIndex;
    };
    fs::path path_;
    SessionSecrets::Ptr credentials_;
    json boot_;
    mutable json signedRelease_, release_;
    std::unique_ptr<fast_index::Index> fastIndex_;
    std::map<size_t,json> fastOverrides_;
    std::shared_ptr<ContainerStorage> storage_;
    std::unique_ptr<btw::GcmReader> cipher_;
    Bytes uuid_;
    uint64_t dataOffset_{}, baseLength_{}, journalEnd_{}, observedLength_{};
    uint64_t stateBytes_{}, resourceSequence_{};
    std::map<std::string, File> files_;
    std::vector<Block> blocks_;
    std::map<std::string, std::optional<Bytes>> changes_;
    std::mutex lock_;
    struct CachedBlock { Bytes data; std::list<size_t>::iterator recent; };
    std::unordered_map<size_t, CachedBlock> cache_;
    std::list<size_t> recent_;
    size_t cacheSize_{};
    Bytes disk(uint64_t, size_t);
    const Bytes &block(size_t);
    void loadJournal();
    std::string originalPath(const File &) const;
    std::string expectedFileHash(const File &) const;
    void loadResourceCommit(const Bytes &, const std::map<uint64_t, uint64_t> &);
    friend class ResourceZipInstaller;
    size_t readImpl(const std::string &, uint64_t, unsigned char *, size_t, bool, bool canonical = false, bool *present = nullptr);
  public:
    Container(const fs::path &, const json &boot);
    Container(std::shared_ptr<ContainerStorage>, const json &boot);
    Container(std::shared_ptr<ContainerStorage>, SessionSecrets::Ptr credentials);
    ~Container();
    const json &release() const;
    const json &releaseInfo()const {return release_;}
    const json &signedRelease() const;
    bool compactIndex()const noexcept {return bool(fastIndex_);}
    const auto &changes()const {
        return changes_;
    }
    const fs::path &path()const {
        return path_;
    }
    bool exists(const std::string &);
    bool directory(const std::string &);
    uint64_t size(const std::string &);
    size_t readAt(const std::string &, uint64_t, unsigned char *, size_t);
    // SDK-only hot path: logical() has already validated and canonicalized it.
    bool readCanonicalAt(const std::string &,uint64_t,unsigned char *,size_t,size_t &);
    size_t readBaseAt(const std::string &, uint64_t, unsigned char *, size_t);
    Bytes readAll(const std::string &, uint64_t maximum = 256ull * 1024 * 1024);
    std::vector<std::string> names();
    void verifyAll(Log, Progress = {});
    void store(const std::string &, const std::optional<Bytes> &);
};

class ContainerWriter {
    SessionSecrets::Ptr credentials_;
    json boot_, release_;
    std::ofstream fileOutput_;
    std::ostream*output_=nullptr;
    SecretKey key_;
    Bytes uuid_;
    std::vector<json> records_;
    uint64_t nextFile_{}, nextBlock_{}, written_{}, expected_{};
    void initialize(const json&);
  public:
    ContainerWriter(const fs::path &, const json &boot, const json &signedRelease);
    ContainerWriter(std::ostream &,const json &boot,const json &signedRelease);
    ContainerWriter(std::ostream &,SessionSecrets::Ptr credentials,const json &signedRelease);
    ~ContainerWriter();
    void file(const json &record, const std::function<void(std::ostream &)> &source);
    void finish();
};
void packEncrypted(const fs::path &, const json &, const json &, const std::vector<Source> &, Log, Progress = {});
void updateEncrypted(const fs::path &, const fs::path &, const json &, const json &, Log, Progress = {});
}
