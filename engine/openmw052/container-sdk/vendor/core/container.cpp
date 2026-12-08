#include "container.hpp"
#include "resource_update.hpp"
#include "crypto_identity.hpp"
#include "resource_overlay_format.hpp"
#include <cstring>
#ifdef _WIN32
#include <windows.h>
#endif
namespace app {
namespace {
uint64_t number(const Bytes &b, size_t o, size_t n) {
    require(o <= b.size() && n <= b.size() - o, "Truncated container");
    uint64_t v = 0;
    for (size_t i = 0; i < n; i++)
        v |= uint64_t(b[o + i]) << (8 * i);
    return v;
}
void put(Bytes &b, uint64_t v, size_t n) {
    for (size_t i = 0; i < n; i++)
        b.push_back(static_cast<unsigned char>(v >> (8 * i)));
}
Bytes nonce(const Bytes &uuid, uint64_t n) {
    Bytes out(uuid.begin(), uuid.begin() + 4);
    put(out, n, 8);
    return out;
}
Bytes aad(const Bytes &uuid, uint64_t file, uint64_t local, uint64_t size) {
    Bytes out = uuid;
    put(out, file, 8);
    put(out, local, 8);
    put(out, size, 8);
    return out;
}
std::string normalized(const std::string &s) {
    return lower(safe(s));
}
bool hashString(const json &j) {
    if (!j.is_string())
        return false;
    auto s = j.get<std::string>();
    return s.size() == 64 && s.find_first_not_of("0123456789abcdef") == std::string::npos;
}
constexpr uint64_t maxJournal = 512ull * 1024 * 1024;
constexpr uint64_t maxState = 64ull * 1024 * 1024;
Bytes authenticated(btw::GcmReader &reader,const char *phase,const Bytes &nonce,
                    const Bytes &cipher,const Bytes &associated) {
    try { return reader.decrypt(nonce,cipher,associated); }
    catch (const btw::AuthenticationError &) { throw btw::AuthenticationError(phase); }
}
// A malformed journal is not an authentication error and is not silently
// discarded. Report the public framing and committed boundary without any
// ciphertext, nonce, plain state or filesystem location.
[[noreturn]] void journalLayoutError(const char *reason,const char *kind,
        uint64_t base,uint64_t cursor,uint64_t committed,uint64_t actual,
        uint64_t length,size_t pending,const std::string &fingerprints) {
    throw std::runtime_error(std::string("Invalid encrypted state record [journal-layout] reason=")+reason
        +" kind="+kind+" base="+std::to_string(base)+" offset="+std::to_string(cursor)
        +" committed="+std::to_string(committed)+" file="+std::to_string(actual)
        +" length="+std::to_string(length)+" pending="+std::to_string(pending)+fingerprints);
}
class Sink final: public std::streambuf {
    Bytes buffer_;
    std::function<void(const unsigned char *, size_t)> consume_;
    int flush() {
        auto n = pptr() - pbase();
        if (n) {
            consume_(reinterpret_cast<unsigned char *>(pbase()), static_cast<size_t>(n));
            setp(reinterpret_cast<char *>(buffer_.data()), reinterpret_cast<char *>(buffer_.data() + buffer_.size()));
        }
        return 0;
    }
    int_type overflow(int_type c)override {
        flush();
        if (c != traits_type::eof()) {
            *pptr() = traits_type::to_char_type(c);
            pbump(1);
        }
        return traits_type::not_eof(c);
    }
    int sync()override {
        return flush();
    }
  public:
    ~Sink()override {
        btw::erase(buffer_.data(), buffer_.size());
    }
    explicit Sink(std::function<void(const unsigned char *, size_t)> f): buffer_(packChunk), consume_(std::move(f)) {
        setp(reinterpret_cast<char *>(buffer_.data()), reinterpret_cast<char *>(buffer_.data() + buffer_.size()));
    }
};
}
Key contentKey(const json &boot) {
    validateCryptoIdentity(boot);
    auto root = btw::unhex(boot.at("contentRoot").get_ref<const std::string &>());
    SecretScope<Bytes> wipeRoot(root);
    const auto domain = bytes("BTW content / 2 / " + boot.at("product").get<std::string>() + "/"
                              + boot.at("keyId").get<std::string>() + "/" + std::to_string(boot.at("keyEpoch").get<uint64_t>()));
    Digest kdf(false, root);
    kdf.add(domain.data(), domain.size());
    auto hash = kdf.finish();
    SecretScope<Bytes> wipeHash(hash);
    Key out{};
    std::copy(hash.begin(), hash.end(), out.begin());
    return out;
}
json encryptedRelease(const json &project, uint64_t build, const std::string &version, std::vector<Source> &sources, Progress progress) {
    uint64_t done = 0, total = 0;
    for (auto &s : sources) total += s.record.at("size").get<uint64_t>();
    if (progress) progress({"index", "", 0, total});
    for (auto &s : sources) {
        auto in = s.open();
        json hashes = json::array();
        Digest all;
        uint64_t remaining = s.record.at("size");
        Bytes chunk(packChunk);
        while (remaining) {
            size_t n = static_cast<size_t>(std::min<uint64_t>(remaining, chunk.size()));
            require(bool(in->read(reinterpret_cast<char *>(chunk.data()), n)), "Source changed while hashing");
            all.add(chunk.data(), n);
            hashes.push_back(hex(btw::sha256(Bytes(chunk.begin(), chunk.begin() + n))));
            remaining -= n;
            done += n;
            if (progress) progress({"index", s.record.at("path"), done, total});
        }
        require(in->get() == std::char_traits<char>::eof()
                && hex(all.finish()) == s.record.at("sha256"), "Source changed while hashing");
        s.record["chunkHashes"] = std::move(hashes);
        btw::erase(chunk.data(), chunk.size());
    }
    auto result = releaseOf(project, build, version, sources);
    result["container"] = "BTWPCK03";
    result["chunkSize"] = packChunk;
    copyCryptoIdentity(result, project);
    validateEncryptedRelease(result, bootOf(project, 1));
    return result;
}
void validateEncryptedRelease(const json &r, const json &boot) {
    validateRelease(r, boot);
    matchCryptoIdentity(r, boot);
    require(r.at("container") == "BTWPCK03" && r.at("chunkSize") == packChunk, "Encrypted BTW v3 release required");
    uint64_t count = 0;
    for (auto &f : r.at("files")) {
        uint64_t size = f.at("size");
        require(size <= uint64_t(INT64_MAX), "Resource is too large");
        auto &hashes = f.at("chunkHashes");
        require(hashes.is_array()
                && hashes.size() == size / packChunk + (size % packChunk != 0), "Invalid signed block count");
        for (auto &h : hashes)
            require(hashString(h), "Invalid signed block hash");
        require(hashes.size() <= 4000000 - count, "Too many resource blocks");
        count += hashes.size();
    }
}
Bytes Container::disk(uint64_t offset, size_t count) {
    require(offset <= uint64_t(INT64_MAX) && count <= uint64_t(INT64_MAX) - offset, "Container offset overflow");
    return storage_->read(offset, count);
}
Container::Container(const fs::path &path, const json &boot)
    : Container(openContainerPath(path, true), boot) {}
Container::Container(std::shared_ptr<ContainerStorage> storage, const json &boot)
    : Container(std::move(storage),SessionSecrets::consume(boot)) {}
Container::Container(std::shared_ptr<ContainerStorage> storage,SessionSecrets::Ptr credentials)
    : path_(storage->pathHint()), credentials_(std::move(credentials)),boot_(credentials_->config()),storage_(std::move(storage)) {
    const auto &boot=boot_;
    try {
        uint64_t actual = storage_->size();
        require(actual >= 128, "Truncated BTW container");
        auto h = disk(0, 128);
        const bool compact=std::memcmp(h.data(),"BTWPCK04",8)==0 && number(h,8,4)==4;
        require((compact || (std::memcmp(h.data(), "BTWPCK03", 8) == 0 && number(h, 8, 4) == 3))
                && number(h, 12, 4) == packChunk,
                "This launcher requires an encrypted BTWPCK03 or BTWPCK04 container; open VHD containers are rejected");
        uuid_ = Bytes(h.begin() + 16, h.begin() + 32);
        Key image{};SecretScope<Key> wipeImage(image);
        credentials_->imageKey(uuid_,image);cipher_.reset(new btw::GcmReader(image));
        btw::erase(image.data(),image.size());cache_.reserve(64);
        uint64_t length = number(h, 32, 8);
        dataOffset_ = number(h, 40, 8);
        baseLength_ = number(h, 64, 8);
        require(length >= 16 && length <= 512ull * 1024 * 1024 && dataOffset_ == 128 + length && baseLength_ >= dataOffset_
                && baseLength_ <= actual && actual - baseLength_ <= resource_overlay::maximumTail, "Invalid encrypted BTW boundaries");
        require(std::all_of(h.begin() + 84, h.end(), [](auto b) {
            return b == 0;
        }), "Unknown BTW header flags");
        Bytes n(h.begin() + 72, h.begin() + 84);
        auto plain = authenticated(*cipher_,"base-index",n,disk(128,static_cast<size_t>(length)),h);
        SecretScope<Bytes> wipePlain(plain);
        if (compact) {
            fastIndex_=std::make_unique<fast_index::Index>(std::move(plain),uuid_,number(h,48,8),number(h,56,8),boot);
            release_=fastIndex_->metadata();
            const auto count=number(h,56,8);blocks_.reserve(static_cast<size_t>(count));
            uint64_t total=0;size_t id=0;
            for(const auto &entry:fastIndex_->entries()){
                const auto name=lower(fastIndex_->path(entry));
                require(files_.emplace(name,File{entry.size,blocks_.size(),id}).second,"Duplicate compact index path");
                uint64_t left=entry.size;
                for(size_t local=0;left;++local){
                    const auto size=std::min<uint64_t>(packChunk,left);
                    require(size+16<=baseLength_-dataOffset_-total,"Invalid compact block range");
                    blocks_.push_back({dataOffset_+total,size,id,local,{},false,fastIndex_->hash(entry,local)});
                    total+=size+16;left-=size;
                }
                ++id;
            }
            require(total==baseLength_-dataOffset_ && blocks_.size()==count,"Unreferenced compact index data");
        } else {
        auto index = json::parse(plain);
        btw::erase(plain.data(), plain.size());
        signedRelease_ = index.at("release");
        release_ = verified(signedRelease_, boot.at("publicKey"));
        validateEncryptedRelease(release_, boot);
        require(number(h, 48, 8) == release_.at("files").size(), "Container file count mismatch");
        uint64_t total = 0, id = 0;
        for (auto &record : release_.at("files")) {
            File f{record.at("size").get<uint64_t>(),blocks_.size(),static_cast<size_t>(id)};
            uint64_t left = record.at("size"), local = 0;
            for (auto &hash : record.at("chunkHashes")) {
                uint64_t size = std::min<uint64_t>(packChunk, left);
                require(size + 16 <= baseLength_ - dataOffset_ - total, "Invalid data range");
                blocks_.push_back({dataOffset_ + total, size, id, local++, hash});
                total += size + 16;
                left -= size;
            }
            files_.emplace(normalized(record.at("path")), std::move(f));
            id++;
        }
        require(dataOffset_ + total == baseLength_
                && blocks_.size() == number(h, 56, 8), "Unreferenced or missing encrypted data");
        }
        loadJournal();
    } catch (...) {
        cipher_.reset();
        for(auto &entry:changes_)if(entry.second)btw::erase(entry.second->data(),entry.second->size());
        throw;
    }
}
std::string Container::originalPath(const File &f) const {
    if (!fastIndex_) return release_.at("files").at(f.recordIndex).at("path");
    const auto changed=fastOverrides_.find(f.recordIndex);
    if(changed!=fastOverrides_.end())return changed->second.at("path");
    return fastIndex_->path(fastIndex_->entries().at(f.recordIndex));
}
std::string Container::expectedFileHash(const File &f) const {
    if (!fastIndex_) return release_.at("files").at(f.recordIndex).at("sha256");
    const auto changed=fastOverrides_.find(f.recordIndex);
    if(changed!=fastOverrides_.end())return changed->second.at("sha256");
    return fastIndex_->fileHash(fastIndex_->entries().at(f.recordIndex));
}
const json &Container::release() const {
    if(fastIndex_ && !release_.contains("files")){
        auto all=json::array();auto &rows=all.get_ref<json::array_t &>();rows.resize(files_.size());
        for(const auto &p:files_){
            const auto slot=p.second.recordIndex;
            const auto updated=fastOverrides_.find(slot);
            rows.at(slot)=updated==fastOverrides_.end()?fastIndex_->record(fastIndex_->entries().at(slot)):updated->second;
        }
        release_["files"]=std::move(all);
    }
    return release_;
}
const json &Container::signedRelease()const {
    if(fastIndex_ && signedRelease_.is_null())signedRelease_=fastIndex_->legacyEnvelope();
    return signedRelease_;
}
Container::~Container() {
    for (auto &p : cache_)
        btw::erase(p.second.data.data(), p.second.data.size());
    for (auto &p : changes_)
        if (p.second)
            btw::erase(p.second->data(), p.second->size());
    cipher_.reset();
}
const Bytes &Container::block(size_t id) {
    auto it = cache_.find(id);
    if (it != cache_.end()) {
        recent_.splice(recent_.end(),recent_,it->second.recent);
        return it->second.data;
    }
    auto &b = blocks_.at(id);
    auto cipher = disk(b.offset, static_cast<size_t>(b.size + 16));
    Bytes plain;SecretScope<Bytes> wipePlain(plain);
    if (b.resourceOverlay) {
        require(b.offset >= 28, "Invalid resource overlay offset");
        const auto head = disk(b.offset-28,28);
        require(resource_overlay::marker(head,"BTWBL004") && resource_overlay::number(head,8,8)==b.size+16,
                "Resource overlay block header mismatch");
        plain = authenticated(*cipher_,"overlay-block",Bytes(head.begin()+16,head.end()),cipher,
                                resource_overlay::associated(head,uuid_));
    } else {
        plain = authenticated(*cipher_,"base-block",nonce(uuid_, id + 1), cipher, aad(uuid_, b.file, b.local, b.size));
    }
    auto digest=btw::sha256(plain);
    require(plain.size()==b.size && (b.fastHash ? std::equal(digest.begin(),digest.end(),b.fastHash) : hex(digest)==b.hash), "Resource authentication failed");
    while (cacheSize_ + plain.size() > 8 * 1024 * 1024 && !recent_.empty()) {
        auto victim = recent_.front();
        recent_.pop_front();
        auto p = cache_.find(victim);
        cacheSize_ -= p->second.data.size();
        btw::erase(p->second.data.data(), p->second.data.size());
        cache_.erase(p);
    }
    const auto position=recent_.insert(recent_.end(),id);
    try {
        auto entry=cache_.try_emplace(id,CachedBlock{}).first;
        entry->second.data.swap(plain);entry->second.recent=position;
        cacheSize_+=entry->second.data.size();return entry->second.data;
    } catch(...) { recent_.erase(position);throw; }
}
void Container::loadJournal() {
    journalEnd_ = baseLength_;
    uint64_t cursor = baseLength_;
    std::map<uint64_t,uint64_t> pendingResources;
    uint64_t pendingBytes = 0;
    auto actual = storage_->size();
    require(actual >= baseLength_, "Container shortened after index authentication");
    observedLength_ = actual;
    // Match the Windows format: the first journal record must begin at the
    // authenticated base boundary. Never skip zeros or other unknown bytes.
    while (cursor < actual) {
        if (actual - cursor < 28)
            break;
        auto head = disk(cursor, 28);
        uint64_t length = number(head, 8, 8);
        auto malformed=[&](const char*reason,const char*kind){
            std::string fingerprints;
            try {
                constexpr uint64_t sample=65536;
                const auto before=std::min(baseLength_,sample), after=std::min(actual-baseLength_,sample);
                const auto last=std::min(actual,sample);
                fingerprints=" headerSHA="+hex(btw::sha256(disk(0,128)))
                    +" baseEndSHA="+hex(btw::sha256(disk(baseLength_-before,size_t(before))))
                    +" tailStartSHA="+hex(btw::sha256(disk(baseLength_,size_t(after))))
                    +" fileEndSHA="+hex(btw::sha256(disk(actual-last,size_t(last))));
            } catch (...) {} // preserve the original structured error
            journalLayoutError(reason,kind,baseLength_,cursor,journalEnd_,actual,length,pendingResources.size(),fingerprints);
        };
        if (resource_overlay::marker(head,"BTWBL004")) {
            if(length<=16||length>packChunk+16)malformed("length","resource-block");
            if (length > actual-cursor-28) break;
            require(pendingResources.size()<4000000 && pendingBytes <= resource_overlay::maximumUpdate
                    && length-16 <= resource_overlay::maximumUpdate-pendingBytes,"Resource update exceeds limits");
            pendingResources.emplace(cursor+28,length-16);pendingBytes+=length-16;
            cursor+=28+length;
            continue;
        }
        if (resource_overlay::marker(head,"BTWRU004")) {
            if(length<18||length>resource_overlay::maximumManifest+16)malformed("length","resource-commit");
            if (length > actual-cursor-28) break;
            auto plain=authenticated(*cipher_,"resource-commit",Bytes(head.begin()+16,head.end()),disk(cursor+28,static_cast<size_t>(length)),
                                      resource_overlay::associated(head,uuid_));
            SecretScope<Bytes> wipe(plain);
            loadResourceCommit(plain,pendingResources);
            pendingResources.clear();pendingBytes=0;
            cursor+=28+length;journalEnd_=cursor;
            continue;
        }
        if(!resource_overlay::marker(head,"BTWST003")) {
            const bool zero=std::all_of(head.begin(),head.end(),[](unsigned char c){return c==0;});
            malformed("unknown-marker",zero?"zero-header":"unknown");
        }
        if(!pendingResources.empty())malformed("state-before-resource-commit","state");
        if(length<21||length>maxState+8192)malformed("length","state");
        if (length > actual - cursor - 28)
            break;
        require(stateBytes_ <= maxJournal && 28+length <= maxJournal-stateBytes_,"Encrypted state journal is full");
        Bytes n(head.begin() + 16, head.end()), ad = head;
        ad.insert(ad.end(), uuid_.begin(), uuid_.end());
        auto plain = authenticated(*cipher_,"state-journal",n,disk(cursor+28,static_cast<size_t>(length)),ad);
        SecretScope<Bytes> wipePlain(plain);
        auto pathLength = number(plain, 0, 4);
        require(pathLength > 0 && pathLength <= 4096 && pathLength + 5 <= plain.size(), "Invalid encrypted state path");
        std::string path(plain.begin() + 4, plain.begin() + 4 + pathLength);
        path = normalized(path);
        require(mutablePath(path), "State cannot replace a protected resource");
        auto mode = plain.at(4 + pathLength);
        require(mode <= 1, "Invalid state operation");
        auto previous=changes_.find(path);
        if(previous!=changes_.end() && previous->second)btw::erase(previous->second->data(),previous->second->size());
        if (mode == 0)
            changes_[path] = std::nullopt;
        else
            changes_[path] = Bytes(plain.begin() + 5 + pathLength, plain.end());
        btw::erase(plain.data(), plain.size());
        cursor += 28 + length;
        journalEnd_ = cursor;
        stateBytes_ += 28+length;
    }
}
bool Container::exists(const std::string &name) {
    auto n = normalized(name);
    auto change = changes_.find(n);
    if (change != changes_.end())
        return bool(change->second);
    return files_.count(n) != 0;
}
bool Container::directory(const std::string &name) {
    if (name.empty())
        return true;
    auto prefix = normalized(name) + "/";
    for (auto fixed : {
                "config", "config/saves", "config/screenshots", "config/cache"
            })
        if (prefix == std::string(fixed) + "/")
            return true;
    for (auto it = changes_.lower_bound(prefix); it != changes_.end() && it->first.rfind(prefix, 0) == 0; ++it)
        if (it->second)
            return true;
    for (auto it = files_.lower_bound(prefix); it != files_.end() && it->first.rfind(prefix, 0) == 0; ++it) {
        auto overlay = changes_.find(it->first);
        if (overlay == changes_.end() || overlay->second)
            return true;
    }
    return false;
}
uint64_t Container::size(const std::string &name) {
    auto n = normalized(name);
    auto state = changes_.find(n);
    if (state != changes_.end()) {
        require(bool(state->second), "Resource deleted");
        return state->second->size();
    }
    auto p = files_.find(n);
    require(p != files_.end(), "Resource not found: " + name);
    return p->second.size;
}
size_t Container::readAt(const std::string &name, uint64_t offset, unsigned char *output, size_t count) {
    std::lock_guard<std::mutex> g(lock_);
    return readImpl(name, offset, output, count, true);
}
bool Container::readCanonicalAt(const std::string &name,uint64_t offset,unsigned char *output,size_t count,size_t &read) {
    std::lock_guard<std::mutex> g(lock_);bool present=true;
    read=readImpl(name,offset,output,count,true,true,&present);return present;
}
size_t Container::readBaseAt(const std::string &name, uint64_t offset, unsigned char *output, size_t count) {
    std::lock_guard<std::mutex> g(lock_);
    return readImpl(name, offset, output, count, false);
}
size_t Container::readImpl(const std::string &name, uint64_t offset, unsigned char *output, size_t count,
                           bool overlay,bool canonical,bool *present) {
    const auto normalizedName=canonical?std::string():normalized(name);
    const auto &n=canonical?name:normalizedName;
    auto state = overlay ? changes_.find(n) : changes_.end();
    if (overlay && state != changes_.end()) {
        if(present&&!state->second){*present=false;return 0;}
        require(bool(state->second), "Resource deleted");
        if (offset >= state->second->size()) return 0;
        count = static_cast<size_t>(std::min<uint64_t>(count, state->second->size() - offset));
        std::copy_n(state->second->data() + offset, count, output);
        return count;
    }
    auto found = files_.find(n);
    if(present&&found==files_.end()){*present=false;return 0;}
    require(found != files_.end(), "Resource not found: " + name);
    auto &file = found->second;
    if (offset >= file.size) return 0;
    count = static_cast<size_t>(std::min<uint64_t>(count, file.size - offset));
    size_t done = 0;
    while (done < count) {
        size_t local = static_cast<size_t>((offset + done) / packChunk), at = static_cast<size_t>((offset + done) % packChunk);
        auto &data = block(file.firstBlock+local);
        auto next = std::min(count - done, data.size() - at);
        std::copy_n(data.data() + at, next, output + done);
        done += next;
    }
    return done;
}
Bytes Container::readAll(const std::string &name, uint64_t maximum) {
    auto length = size(name);
    require(length <= maximum, "Resource exceeds memory limit: " + name);
    Bytes b(static_cast<size_t>(length));
    require(readAt(name, 0, b.data(), b.size()) == b.size(), "Truncated resource");
    return b;
}
std::vector<std::string> Container::names() {
    if(changes_.empty()){std::vector<std::string> out;out.reserve(files_.size());for(const auto &p:files_)out.push_back(p.first);return out;}
    std::set<std::string> names;
    for (auto &p : files_)
        names.insert(p.first);
    for (auto &p : changes_)
        if (p.second)
            names.insert(p.first);
        else
            names.erase(p.first);
    return {names.begin(), names.end()};
}
void Container::verifyAll(Log log, Progress progress) {
    size_t n = 0;
    uint64_t done = 0, size = 0;
    for (auto &p : files_) size += p.second.size;
    if (progress) progress({"verify", "", 0, size});
    for (auto &p : files_) {
        Digest hash;
        Bytes b(packChunk);SecretScope<Bytes> wipeBuffer(b);
        uint64_t offset = 0, total = p.second.size;
        while (offset < total) {
            size_t k = static_cast<size_t>(std::min<uint64_t>(packChunk, total - offset));
            {
                std::lock_guard<std::mutex> g(lock_);
                auto &data = block(p.second.firstBlock+offset/packChunk);
                std::copy(data.begin(), data.end(), b.begin());
            }
            hash.add(b.data(), k);
            offset += k;
            done += k;
            if (progress) progress({"verify", p.first, done, size});
        }
        require(hex(hash.finish()) == expectedFileHash(p.second), "Resource digest mismatch: " + p.first);
        btw::erase(b.data(), b.size());
        if (++n % 500 == 0)
            log("Verified resources: " + std::to_string(n));
    }
}
void Container::store(const std::string &name, const std::optional<Bytes> &data) {
    auto path = normalized(name);
    require(mutablePath(path), "Protected resource is read-only");
    require(!data || data->size() <= maxState, "State file exceeds 64 MiB");
    Bytes plain;SecretScope<Bytes> wipePlain(plain);
    plain.reserve(5+path.size()+(data?data->size():0));
    put(plain, path.size(), 4);
    plain.insert(plain.end(), path.begin(), path.end());
    plain.push_back(data ? 1 : 0);
    if (data)
        plain.insert(plain.end(), data->begin(), data->end());
    auto n = btw::randomBytes(12);
    Bytes h = bytes("BTWST003");
    put(h, plain.size() + 16, 8);
    h.insert(h.end(), n.begin(), n.end());
    Bytes ad = h;
    ad.insert(ad.end(), uuid_.begin(), uuid_.end());
    Key image{};SecretScope<Key> wipeImage(image);credentials_->imageKey(uuid_,image);
    auto cipher = btw::encryptGcm(image, n, plain, ad);
    btw::erase(image.data(),image.size());
    btw::erase(plain.data(), plain.size());
    std::lock_guard<std::mutex> g(lock_);
    require(stateBytes_ + h.size() + cipher.size() <= maxJournal, "Encrypted state journal is full");
    storage_->appendState(observedLength_, journalEnd_, h, cipher);
    journalEnd_ += h.size() + cipher.size();
    stateBytes_ += h.size() + cipher.size();
    observedLength_ = journalEnd_;
    auto old = changes_.find(path);
    if (old != changes_.end() && old->second)
        btw::erase(old->second->data(), old->second->size());
    changes_[path] = data;
}
ContainerWriter::ContainerWriter(const fs::path &path, const json &boot, const json &signedRelease): credentials_(SessionSecrets::consume(boot)),boot_(credentials_->config()),
    release_(verified(signedRelease, boot.at("publicKey"))), uuid_(btw::randomBytes(16)) {
    require(!fs::exists(path), "Destination already exists");
    fileOutput_.open(path, std::ios::binary);
    require(bool(fileOutput_), "Cannot create encrypted container");
    output_=&fileOutput_;
    initialize(signedRelease);
}
ContainerWriter::ContainerWriter(std::ostream&out,const json&boot,const json&signedRelease)
    :ContainerWriter(out,SessionSecrets::consume(boot),signedRelease) {}
ContainerWriter::ContainerWriter(std::ostream&out,SessionSecrets::Ptr credentials,const json&signedRelease)
    :credentials_(std::move(credentials)),boot_(credentials_->config()),
    release_(verified(signedRelease,boot_.at("publicKey"))),output_(&out),uuid_(btw::randomBytes(16)){
    initialize(signedRelease);
}
void ContainerWriter::initialize(const json&signedRelease){
    credentials_->imageKey(uuid_,key_.value);
    validateEncryptedRelease(release_,boot_);
    json index{{"release", signedRelease}};
    auto plain = bytes(index.dump());SecretScope<Bytes> wipePlain(plain);
    require(plain.size() + 16 <= 512ull * 1024 * 1024, "Container index too large");
    uint64_t total = 128 + plain.size() + 16, blocks = 0;
    for (auto &f : release_.at("files")) {
        records_.push_back(f);
        uint64_t size = f.at("size"), count = f.at("chunkHashes").size();
        require(size <= uint64_t(INT64_MAX) - total
                && count <= (uint64_t(INT64_MAX) - total - size) / 16, "Container length overflow");
        total += size + count * 16;
        blocks += count;
    }
    Bytes header = bytes("BTWPCK03");
    put(header, 3, 4);
    put(header, packChunk, 4);
    header.insert(header.end(), uuid_.begin(), uuid_.end());
    put(header, plain.size() + 16, 8);
    put(header, 128 + plain.size() + 16, 8);
    put(header, records_.size(), 8);
    put(header, blocks, 8);
    put(header, total, 8);
    auto n = nonce(uuid_, 0);
    header.insert(header.end(), n.begin(), n.end());
    header.resize(128, 0);
    auto cipher = btw::encryptGcm(key_.value, n, plain, header);
    btw::erase(plain.data(), plain.size());
    output_->write(reinterpret_cast<char *>(header.data()), header.size());
    output_->write(reinterpret_cast<char *>(cipher.data()), cipher.size());
    written_ = header.size() + cipher.size();
    expected_ = total;
}
ContainerWriter::~ContainerWriter() = default;
void ContainerWriter::file(const json &record, const std::function<void(std::ostream &)> &source) {
    require(nextFile_ < records_.size() && records_.at(nextFile_) == record, "Container source order mismatch");
    uint64_t local = 0, total = 0;
    Digest whole;
    Sink sink([&](const unsigned char *data, size_t count) {
        uint64_t expected = record.at("size");
        require(total <= expected && count <= expected - total
                && local < record.at("chunkHashes").size(), "Source exceeds signed resource size");
        require(count == std::min<uint64_t>(packChunk, expected - total), "Unexpected resource block size");
        Bytes plain(data, data + count);
        require(hex(btw::sha256(plain)) == record.at("chunkHashes").at(local), "Source changed: signed block digest mismatch");
        whole.add(data, count);
        auto cipher = btw::encryptGcm(key_.value, nonce(uuid_, nextBlock_ + 1), plain, aad(uuid_, nextFile_, local, count));
        btw::erase(plain.data(), plain.size());
        output_->write(reinterpret_cast<char *>(cipher.data()), cipher.size());
        require(bool(*output_), "Cannot write encrypted data");
        written_ += cipher.size();
        total += count;
        local++;
        nextBlock_++;
    });
    std::ostream stream(&sink);
    stream.exceptions(std::ios::badbit | std::ios::failbit);
    source(stream);
    stream.flush();
    require(total == record.at("size").get<uint64_t>() && local == record.at("chunkHashes").size()
            && hex(whole.finish()) == record.at("sha256"), "Source digest mismatch");
    nextFile_++;
}
void ContainerWriter::finish() {
    require(nextFile_ == records_.size() && written_ == expected_, "Incomplete encrypted container");
    output_->flush();
    require(bool(*output_), "Cannot flush encrypted container");
    if(fileOutput_.is_open())fileOutput_.close();
}
void packEncrypted(const fs::path &out, const json &boot, const json &signedRelease, const std::vector<Source> &sources,
                   Log log, Progress progress) {
    uint64_t done = 0, total = 0;
    for (auto &s : sources) total += s.record.at("size").get<uint64_t>();
    if (progress) progress({"encrypt", "", 0, total});
    ContainerWriter writer(out, boot, signedRelease);
    for (size_t i = 0; i < sources.size(); i++) {
        auto &s = sources[i];
        writer.file(s.record, [&](std::ostream & dest) {
            auto in = s.open();
            std::array<char, packChunk> buffer;
            uint64_t left = s.record.at("size");
            while (left) {
                auto count = static_cast<size_t>(std::min<uint64_t>(left, buffer.size()));
                require(bool(in->read(buffer.data(), count)), "Source changed during packaging");
                dest.write(buffer.data(), count);
                require(bool(dest), "Cannot write encrypted container");
                left -= count;
                done += count;
                if (progress) progress({"encrypt", s.record.at("path"), done, total});
            }
            btw::erase(buffer.data(), buffer.size());
            require(in->get() == std::char_traits<char>::eof(), "Source changed");
        });
        if ((i + 1) % 500 == 0)
            log("Encrypted resources: " + std::to_string(i + 1));
    }
    writer.finish();
}
void updateEncrypted(const fs::path &oldPath, const fs::path &newPath, const json &feed, const json &boot, Log log, Progress progress) {
    Container old(oldPath, boot);
    auto target = validateFeed(feed, old.release(), boot);
    validateEncryptedRelease(target, boot);
    auto zipPath = oldPath.parent_path() / "update.zip.part";
    require(fs::file_size(zipPath) == feed.at("zipSize").get<uint64_t>()
            && hashFileProgress(zipPath, progress) == feed.at("zipSha256"), "Wrong encrypted update ZIP");
    Zip zip(zipPath);
    const bool embedded = feed.value("embeddedManifest", false);
    const auto mapping = feed.value("resourceMapping", std::string());
    const bool resources = mapping == dataFilesMapping;
    require(mapping.empty() || resources, "Unsupported update resource mapping");
    const std::string prefix = feed.value("zipPrefix", std::string());
    require(resources ? prefix.empty() : (prefix.empty() || (embedded && prefix == "BTW/")), "Unsupported update ZIP layout");
    if (resources) {
        require(feed.at("baseBuild") == 0 || feed.at("baseBuild") == old.release().at("build"),
                "Resource delta ZIP requires its exact previous signed release");
        validateResourceOnlyTarget(old.release(), target);
        if (log) log("Mapping every signed ZIP resource into Data Files; subdirectories and installed files are retained.");
    }
    if (embedded) {
        auto manifest = verified(json::parse(zip.readMetadata("_btw_update.json", boot.at("zipPassword"))), boot.at("publicKey"));
        require(manifest.at("format") == "BTW-ZIP-UPDATE-1" && manifest.at("product") == boot.at("product")
                && manifest.at("baseBuild") == feed.at("baseBuild") && manifest.at("zipPrefix") == prefix
                && manifest.value("resourceMapping", std::string()) == mapping
                && manifest.at("release") == feed.at("release"), "Embedded update signature does not match the selected release");
    }
    std::map<std::string, json> before;
    for (auto &f : old.release().at("files"))
        before.emplace(f.at("path"), f);
    std::set<std::string> required;
    for (auto &f : target.at("files")) {
        std::string name = f.at("path");
        auto previous = before.find(name);
        if ((feed.at("baseBuild") == 0 && (!resources || isDataFilesPath(name)))
                || previous == before.end() || previous->second.at("size") != f.at("size")
                || previous->second.at("sha256") != f.at("sha256"))
            required.insert(name);
    }
    std::map<std::string, std::string> mapped;
    if (resources) {
        mapped = resourceZipIndex(zip.list());
        if (!embedded)
            require(zip.list().count(resourceManifestName) == 0, "Unexpected embedded manifest in a signed-JSON resource ZIP");
        std::map<std::string, json> signedFiles;
        for (const auto &file : target.at("files")) signedFiles.emplace(lower(file.at("path")), file);
        for (const auto &entry : mapped) {
            const auto found = signedFiles.find(entry.first);
            require(found != signedFiles.end() && isDataFilesPath(found->second.at("path")),
                    "ZIP resource is not included in the signed Data Files release: " + entry.second);
            require(zip.list().at(entry.second).size == found->second.at("size").get<uint64_t>(),
                    "Signed Data Files resource size differs: " + entry.second);
        }
        for (const auto &name : required)
            require(mapped.count(lower(name)) != 0, "Changed Data Files resource is missing from ZIP: " + name);
    } else {
        require(required.size() + (embedded ? 1 : 0) == zip.list().size(), "Unexpected update ZIP contents");
        for (auto &p : zip.list())
            require((embedded && p.first == "_btw_update.json")
                    || (p.first.rfind(prefix, 0) == 0 && required.count(p.first.substr(prefix.size()))), "Unexpected update resource");
    }
    ContainerWriter writer(newPath, boot, feed.at("release"));
    size_t count = 0;
    for (auto &f : target.at("files")) {
        std::string name = f.at("path");
        if (progress) progress({"update", name, count, target.at("files").size()});
        writer.file(f, [&](std::ostream & dest) {
            const auto resource = resources ? mapped.find(lower(name)) : mapped.end();
            if (resources ? resource != mapped.end() : required.count(name) != 0) {
                auto &e = zip.list().at(resources ? resource->second : prefix + name);
                require(e.size == f.at("size").get<uint64_t>(), "Update resource size mismatch");
                zip.extract(e, boot.at("zipPassword"), &dest, f.at("sha256"), progress);
            } else {
                Bytes b(packChunk);
                uint64_t at = 0, size = f.at("size");
                while (at < size) {
                    auto n = old.readBaseAt(name, at, b.data(), static_cast<size_t>(std::min<uint64_t>(b.size(), size - at)));
                    require(n > 0, "Truncated existing resource");
                    dest.write(reinterpret_cast<char *>(b.data()), n);
                    at += n;
                    if (progress) progress({"update-copy", name, at, size});
                }
                btw::erase(b.data(), b.size());
            }
        });
        if (++count % 500 == 0)
            log("Updated encrypted resources: " + std::to_string(count));
    }
    writer.finish();
    Container next(newPath, boot);
    size_t journalCount = 0;
    for (auto &p : old.changes()) {
        if (progress) progress({"journal", p.first, journalCount, old.changes().size()});
        next.store(p.first, p.second);
        ++journalCount;
    }
    if (progress) progress({"journal", "", journalCount, old.changes().size()});
    next.verifyAll(log, progress);
}
}
