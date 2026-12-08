#pragma once
#include "common.hpp"
#include <cstring>
#include <string_view>
#include <limits>

namespace app::fast_index {
constexpr uint32_t chunk = 262144;
constexpr uint32_t maxFiles = 1000000, maxBlocks = 4000000;
constexpr size_t sigSize = 384, maxMetadata = 64*1024, maxWire = 512ull*1024*1024 - 16;
constexpr char marker[] = "BTWIDX01";

inline void put(Bytes &out, uint64_t value, size_t width) {
    for (size_t i=0;i<width;++i) out.push_back(static_cast<unsigned char>(value>>(8*i)));
}
inline uint64_t count(uint64_t size) { return size/chunk + (size%chunk!=0); }
inline void add(Bytes &out,const Bytes &data) { out.insert(out.end(),data.begin(),data.end()); }
inline void addHash(Bytes &out,const json &value) {
    const auto &hex=value.get_ref<const std::string &>();
    require(hex.size()==64 && hex.find_first_not_of("0123456789abcdef")==std::string::npos,
            "Invalid compact index hash");
    add(out,btw::unhex(hex));
}
inline Bytes encode(const json &release,const json &legacy,const Bytes &uuid,const std::string &privateKey) {
    require(uuid.size()==16 && release.at("files").size()<=maxFiles,"Invalid compact index identity");
    const auto legacySig=btw::unhex(legacy.at("signature"));
    require(legacySig.size()==sigSize && legacy.at("payload")==release.dump(),"Noncanonical signed release");
    json meta=json::object();
    for(auto it=release.begin();it!=release.end();++it)if(it.key()!="files")meta[it.key()]=it.value();
    auto encodedMeta=json::to_cbor(meta);
    require(!encodedMeta.empty() && encodedMeta.size()<=maxMetadata,"Compact metadata too large");
    Bytes out(marker,marker+8);
    add(out,uuid);put(out,encodedMeta.size(),4);put(out,release.at("files").size(),4);
    add(out,legacySig);add(out,encodedMeta);
    for(const auto &r:release.at("files")) {
        require(r.size()==5,"Unsupported compact resource metadata");
        const auto &path=r.at("path").get_ref<const std::string &>();
        const auto size=r.at("size").get<uint64_t>();
        const auto &hashes=r.at("chunkHashes");
        require(!path.empty() && path.size()<=4096 && hashes.size()==count(size),"Invalid compact record");
        put(out,path.size(),2);put(out,r.at("mutable").get<bool>()?1:0,2);put(out,size,8);
        addHash(out,r.at("sha256"));
        out.insert(out.end(),path.begin(),path.end());
        for(const auto &hash:hashes)addHash(out,hash);
        require(out.size()<=maxWire-sigSize,"Compact index too large");
    }
    auto signature=signData(privateKey,out);
    require(signature.size()==sigSize,"Unexpected compact index signature size");
    add(out,signature);
    return out;
}
struct Entry {
    uint64_t size;
    uint32_t pathOffset, hashOffset;
    uint16_t pathLength;
    bool writable;
};
class Index {
    Bytes body_;
    Bytes signature_;
    std::vector<Entry> entries_;
    json metadata_;
    size_t at_=0;
    const unsigned char *take(size_t n) {
        require(at_<=body_.size() && n<=body_.size()-at_,"Truncated compact index");
        const auto *p=body_.data()+at_;at_+=n;return p;
    }
    uint64_t number(size_t width) {
        const auto *p=take(width);uint64_t v=0;
        for(size_t i=0;i<width;++i)v|=uint64_t(p[i])<<(8*i);
        return v;
    }
  public:
    Index(Bytes body,const Bytes &uuid,uint64_t files,uint64_t blocks,const json &boot)
        :body_(std::move(body)) {
        require(body_.size()>=32+2*sigSize && body_.size()<=maxWire
                && files && files<=maxFiles && blocks<=maxBlocks,"Invalid compact index bounds");
        signature_.assign(body_.end()-sigSize,body_.end());body_.resize(body_.size()-sigSize);
        require(std::memcmp(take(8),marker,8)==0 && uuid.size()==16 && std::memcmp(take(16),uuid.data(),16)==0,
                "Compact index is for another image");
        const auto metaLength=number(4), fileCount=number(4);
        require(fileCount==files && metaLength && metaLength<=maxMetadata,"Invalid compact index counts");
        const auto &pub=boot.at("publicKey");
        btw::PublicKey publicKey{btw::unhex(pub.at("modulus")),btw::unhex(pub.at("exponent"))};
        require(btw::verifySignature(publicKey,body_,signature_),"Invalid compact index publisher signature");
        take(sigSize);
        const auto *meta=take(static_cast<size_t>(metaLength));
        metadata_=json::from_cbor(meta,meta+metaLength);
        require(metadata_.is_object() && !metadata_.contains("files")
                && metadata_.at("format")=="BTW-PORTABLE-RELEASE-1" && metadata_.at("container")=="BTWPCK03"
                && metadata_.at("chunkSize")==chunk && metadata_.at("product")==boot.at("product")
                && releaseClientMatches(metadata_,boot) && metadata_.at("keyId")==boot.at("keyId")
                && metadata_.at("cryptoScheme")==boot.at("cryptoScheme") && metadata_.at("keyEpoch")==boot.at("keyEpoch")
                && metadata_.at("build").is_number_unsigned()
                && metadata_.at("build").get<uint64_t>()>=boot.at("minimumBuild").get<uint64_t>()
                && metadata_.at("version").is_string(),"Invalid compact index release identity");
        require(fileCount<=(body_.size()-at_)/45,"Compact index file count exceeds data");
        entries_.reserve(static_cast<size_t>(fileCount));
        uint64_t checkedBlocks=0;bool client=false;
        const auto &clientPath=metadata_.at("client").get_ref<const std::string &>();
        for(size_t id=0;id<fileCount;++id) {
            const auto len=number(2), flags=number(2), size=number(8), n=count(size);
            require(len && len<=4096 && flags<=1 && size<=uint64_t(INT64_MAX) && n<=blocks-checkedBlocks,
                    "Invalid compact index record");
            take(32);
            Entry e{size,static_cast<uint32_t>(at_),0,static_cast<uint16_t>(len),flags!=0};
            const auto *p=take(static_cast<size_t>(len));
            const std::string path(reinterpret_cast<const char*>(p),static_cast<size_t>(len));
            require(path==safe(path) && lower(path).rfind(".btw-meta/",0)!=0
                    && (e.writable==mutablePath(path) || (!e.writable && lower(path)=="btwcore.ini")),
                    "Unsafe compact index path");
            if(path==clientPath)client=true;
            e.hashOffset=static_cast<uint32_t>(at_);
            take(static_cast<size_t>(n)*32);checkedBlocks+=n;entries_.push_back(e);
        }
        require(at_==body_.size() && checkedBlocks==blocks && client,"Incomplete or overlong compact index");
    }
    const json &metadata()const {return metadata_;}
    const auto &entries()const {return entries_;}
    std::string path(const Entry &e) const {return {reinterpret_cast<const char*>(body_.data()+e.pathOffset),e.pathLength};}
    const unsigned char *hash(const Entry &e,size_t i)const {return body_.data()+e.hashOffset+i*32;}
    std::string fileHash(const Entry &e)const {return btw::hex(body_.data()+e.pathOffset-32,32);}
    json record(const Entry &e)const {
        auto hashes=json::array();
        const auto n=count(e.size);hashes.get_ref<json::array_t &>().reserve(static_cast<size_t>(n));
        for(size_t i=0;i<n;++i)hashes.push_back(btw::hex(hash(e,i),32));
        return json{{"path",path(e)},{"size",e.size},{"sha256",fileHash(e)},{"mutable",e.writable},{"chunkHashes",std::move(hashes)}};
    }
    json legacyEnvelope()const {
        auto release=metadata_;
        auto files=json::array();files.get_ref<json::array_t &>().reserve(entries_.size());
        for(const auto &e:entries_)files.push_back(record(e));
        release["files"]=std::move(files);
        return json{{"payload",release.dump()},{"signature",btw::hex(body_.data()+32,sigSize)}};
    }
    Bytes wire()const {auto copy=body_;add(copy,signature_);return copy;}
};
}
