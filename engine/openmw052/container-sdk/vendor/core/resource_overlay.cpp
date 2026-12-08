#include "container.hpp"
#include "plain_update.hpp"
#include "plain_zip.hpp"
#include "resource_overlay_format.hpp"
#include "resource_update.hpp"
#include "resource_paths.hpp"
#include "legacy_channel.hpp"
#include "crypto_identity.hpp"
#include <cstring>

namespace app {
namespace {
bool begins(const std::string &value,const std::string &prefix) {
    return value.rfind(prefix,0)==0;
}
std::string canonicalVersion(const std::string &raw) {
    const auto values=numericVersion(raw);std::string result;
    for(auto value:values) if(value>=0){if(!result.empty())result+='.';result+=std::to_string(value);}
    return result;
}
}

void Container::loadResourceCommit(const Bytes &plain,const std::map<uint64_t,uint64_t> &pending) {
    const auto manifest=json::parse(plain);
    require(manifest.at("format")=="BTW-RESOURCE-OVERLAY-1" && manifest.at("product")==boot_.at("product")
            && manifest.at("keyId")==boot_.at("keyId") && manifest.at("previousBuild")==release_.at("build")
            && manifest.at("previousVersion")==release_.at("version"),"Resource update does not match installed container");
    const auto before=release_.at("build").get<uint64_t>();
    require(manifest.at("build").is_number_unsigned() && manifest.at("build").get<uint64_t>()==before
            && resourceSequence_<UINT64_MAX && manifest.at("previousSequence")==resourceSequence_
            && manifest.at("sequence").is_number_unsigned()
            && manifest.at("sequence").get<uint64_t>()==resourceSequence_+1,"Invalid resource update sequence");
    const auto version=manifest.at("version").get<std::string>();
    require(version==canonicalVersion(version) && numericVersion(version)>numericVersion(release_.at("version")),
            "Resource update version must increase");
    const auto &records=manifest.at("files");
    require(records.is_array() && !records.empty() && records.size()<=1000000,"Invalid resource update file count");
    struct Replacement {File file;const json *metadata;};
    std::map<std::string,Replacement> replacements;
    ResourcePaths paths;
    for(const auto &file:files_)paths.base(originalPath(file.second));
    std::set<std::string> mappedNames;
    std::vector<Block> added;
    std::set<uint64_t> referenced;
    size_t newFiles=0;
    for(const auto &item:records) {
        const auto &record=item.at("record");
        const auto path=record.at("path").get<std::string>();
        const auto name=lower(safe(path));
        require(paths.destination(path)==path && mappedNames.insert(plainZipCollisionKey(path)).second,
                "Resource update path collides with another destination");
        require(safe(path)==path && isDataFilesPath(path) && record.at("mutable")==false
                && record.at("size").is_number_unsigned() && canonicalHex(record.at("sha256"),64),
                "Invalid resource update destination");
        require(replacements.count(name)==0,"Duplicate resource update destination");
        for(auto slash=name.find('/');slash!=std::string::npos;slash=name.find('/',slash+1)) {
            const auto parent=name.substr(0,slash);
            require(files_.count(parent)==0 && replacements.count(parent)==0,"Resource parent is an existing file");
        }
        const auto prefix=name+"/";
        const auto child=files_.lower_bound(prefix);
        const auto localChild=replacements.lower_bound(prefix);
        require((child==files_.end() || !begins(child->first,prefix))
                && (localChild==replacements.end() || !begins(localChild->first,prefix)),"Resource file conflicts with a directory");
        const auto size=record.at("size").get<uint64_t>();
        const auto &hashes=record.at("chunkHashes"),&offsets=item.at("offsets");
        const auto count=size/packChunk+(size%packChunk!=0);
        require(size<=resource_overlay::maximumUpdate && hashes.is_array() && offsets.is_array()
                && hashes.size()==count && offsets.size()==count && count<=4000000
                && added.size()<=4000000-count && blocks_.size()<=4000000-added.size()-count,
                "Invalid resource update blocks");
        File file{size,blocks_.size()+added.size(),0};uint64_t left=size;
        for(size_t i=0;i<count;++i) {
            require(canonicalHex(hashes[i],64) && offsets[i].is_number_unsigned(),"Invalid resource block metadata");
            const auto offset=offsets[i].get<uint64_t>(),bytes=std::min<uint64_t>(left,packChunk);
            const auto found=pending.find(offset);
            require(found!=pending.end() && found->second==bytes && referenced.insert(offset).second,
                    "Resource block references an uncommitted or duplicate payload");
            added.push_back({offset,bytes,0,0,hashes[i].get<std::string>(),true});left-=bytes;
        }
        if(files_.count(name)==0)++newFiles;
        replacements.emplace(name,Replacement{file,&record});
    }
    require(referenced.size()==pending.size() && files_.size()<=1000000-newFiles,
            "Unreferenced resource payload or excessive file count");
    blocks_.insert(blocks_.end(),added.begin(),added.end());
    // This is effective local metadata. The original publisher envelope remains
    // in signedRelease_; do not describe the ordinary ZIP as publisher-signed.
    for(auto &item:replacements){
        auto existing=files_.find(item.first);
        const auto index=existing==files_.end()?files_.size():existing->second.recordIndex;
        item.second.file.recordIndex=index;
        if(fastIndex_)fastOverrides_[index]=*item.second.metadata;
        else if(existing==files_.end())release_["files"].push_back(*item.second.metadata);
        else release_["files"].at(index)=*item.second.metadata;
        files_[item.first]=item.second.file;
    }
    if(fastIndex_)release_.erase("files");
    release_["build"]=manifest.at("build");release_["version"]=version;
    resourceSequence_=manifest.at("sequence").get<uint64_t>();
    release_["plainResourceUpdate"]=json{{"format","BTW-RESOURCE-OVERLAY-1"},{"minimumReader","0.7.4"},
        {"publisherSigned",false},{"sequence",resourceSequence_},{"files",records.size()}};
}

}

#include "plain_update.hpp"
namespace app {
PlainResourceLayout ResourceZipInstaller::validate(const json&release,const PlainZip&zip,Progress progress,bool verifyPayload) {
    require(!zip.list().empty(),"Resource ZIP contains no files");
    ResourcePaths paths;for(const auto&f:release.at("files"))paths.base(f.at("path"));
    PlainResourceLayout result;std::set<std::string> collisions;
    for(const auto&item:zip.list()) {
        const auto path=paths.destination(resourceZipPath(item.first));
        require(collisions.insert(plainZipCollisionKey(path)).second && result.files.emplace(path,item.first).second,
                "ZIP paths collide inside Data Files");
        require(item.second.size<=resource_overlay::maximumUpdate-result.total,"ZIP resources exceed size limit");
        result.total+=item.second.size;
        const uint64_t blocks=item.second.size/packChunk+(item.second.size%packChunk!=0);
        require(blocks<=4000000,"Too many resource update blocks");
        const uint64_t metadata=512+uint64_t(path.size())*6+blocks*96;
        require(metadata<=resource_overlay::maximumManifest-result.overhead,"Resource update manifest exceeds limit");
        result.overhead+=metadata;
    }
    if(!verifyPayload){
        if(progress)progress({"zip-verify","",result.files.size(),result.files.size()});
        return result;
    }
    size_t done=0;
    for(const auto&item:result.files) {
        if(progress)progress({"zip-verify",item.first,done,result.files.size()});
        zip.extract(zip.list().at(item.second),[](const unsigned char*,size_t){},progress);++done;
    }
    if(progress)progress({"zip-verify","",done,result.files.size()});
    return result;
}
uint64_t ResourceZipInstaller::estimatedSize(const Container&old,const PlainResourceLayout&layout) {
    uint64_t size=old.journalEnd_;require(size<=uint64_t(INT64_MAX)-layout.overhead-44,"Candidate size overflow");
    size+=layout.overhead+44;
    const auto blocks=layout.total/packChunk+layout.files.size();
    require(layout.total<=uint64_t(INT64_MAX)-size && blocks<=(uint64_t(INT64_MAX)-size-layout.total)/44,"Candidate size overflow");
    return size+layout.total+blocks*44;
}
void ResourceZipInstaller::apply(Container&old,std::shared_ptr<ContainerStorage>output,const PlainZip&zip,
                                const PlainResourceLayout&layout,const std::string&version,Progress progress) {
    install(old,std::move(output),zip,layout,version,std::move(progress),false,{});
}
void ResourceZipInstaller::append(Container&old,std::shared_ptr<ContainerStorage>output,const PlainZip&zip,
                                  const PlainResourceLayout&layout,const std::string&version,Progress progress,
                                  const std::function<void()>&checkZip) {
    output->lockPrivateAppend();
    struct Unlock{ContainerStorage&out;~Unlock(){out.unlockPrivateAppend();}} unlock{*output};
    require(output->identity()==old.storage_->identity() && output->size()==old.observedLength_,
            "Private container changed since opening; reconnect it");
    const auto originalEnd=old.journalEnd_;
    const auto size=estimatedSize(old,layout);
    require(size-originalEnd<=output->availableBytes(),"Insufficient free space for encrypted update");
    require(size-old.baseLength_<=resource_overlay::maximumTail,"Resource history size exceeds limit");
    bool started=false;
    try {
        if(progress)progress({"update-resources","",0,layout.total});
        started=true;
        if(output->size()!=originalEnd)output->truncate(originalEnd);
        install(old,output,zip,layout,version,std::move(progress),true,checkZip);
    }catch(...) {
        if(started){
            // Never restore an abandoned uncommitted tail; only previously committed bytes survive.
            output->truncate(originalEnd);output->sync();old.observedLength_=originalEnd;
        }
        throw;
    }
}
void ResourceZipInstaller::install(Container&old,std::shared_ptr<ContainerStorage>output,const PlainZip&zip,
                                   const PlainResourceLayout&layout,const std::string&remoteVersion,
                                   Progress progress,bool append,const std::function<void()>&checkZip) {
    const auto version=canonicalVersion(remoteVersion);
    require(numericVersion(version)>numericVersion(old.release_.at("version")),"ZIP version is not newer than installed resources");
    require(old.resourceSequence_<UINT64_MAX,"Resource update sequence exhausted");
    if(append)require(output->size()==old.journalEnd_ && output->identity()==old.storage_->identity(),"Private update destination changed");
    else {
        require(old.storage_->size()==old.observedLength_,"Container changed before update");
        require(output->size()==0 && output->identity()!=old.storage_->identity(),"Candidate must be distinct and empty");
    }
    Key image{};SecretScope<Key> wipeImage(image);old.credentials_->imageKey(old.uuid_,image);
    if(!append) {
        uint64_t copied=0;
        while(copied<old.journalEnd_) {
            const auto n=size_t(std::min<uint64_t>(1024*1024,old.journalEnd_-copied));
            auto data=old.disk(copied,n);output->write(copied,data);copied+=n;
            if(progress)progress({"update-copy","BTW.btw",copied,old.journalEnd_});
        }
        require(old.storage_->size()==old.observedLength_,"Container changed during update");
    }
    std::map<uint64_t,uint64_t> pending;
    json records=json::array();uint64_t done=0,written=old.journalEnd_;
    for(const auto&mapping:layout.files) {
        const auto&entry=zip.list().at(mapping.second);const auto&path=mapping.first;
        json hashes=json::array(),offsets=json::array();Digest whole;
        Bytes chunk;chunk.reserve(packChunk);SecretScope<Bytes>wipeChunk(chunk);uint64_t size=0;
        auto flush=[&] {
            if(chunk.empty())return;
            auto head=resource_overlay::header("BTWBL004",chunk.size()+16);
            auto cipher=btw::encryptGcm(image,Bytes(head.begin()+16,head.end()),chunk,resource_overlay::associated(head,old.uuid_));
            require(written<=uint64_t(INT64_MAX)-head.size()-cipher.size(),"Resource container size overflow");
            offsets.push_back(written+head.size());hashes.push_back(hex(btw::sha256(chunk)));
            if(append)pending.emplace(written+head.size(),chunk.size());
            output->write(written,head);written+=head.size();output->write(written,cipher);written+=cipher.size();
            btw::erase(chunk.data(),chunk.size());chunk.clear();
        };
        zip.extract(entry,[&](const unsigned char*data,size_t count) {
            require(size<=entry.size&&count<=entry.size-size,"ZIP resource exceeds declared size");
            whole.add(data,count);size+=count;
            while(count){const auto take=std::min<size_t>(count,packChunk-chunk.size());chunk.insert(chunk.end(),data,data+take);data+=take;count-=take;if(chunk.size()==packChunk)flush();}
            if(progress)progress({"update-resources",path,done+size,layout.total});
        },progress);
        flush();require(size==entry.size,"ZIP resource size mismatch");
        records.push_back(json{{"record",json{{"path",path},{"size",size},{"sha256",hex(whole.finish())},
                    {"chunkHashes",hashes},{"mutable",false}}},{"offsets",offsets}});done+=size;
    }
    const auto manifest=json{{"format","BTW-RESOURCE-OVERLAY-1"},{"product",old.boot_.at("product")},{"keyId",old.boot_.at("keyId")},
        {"previousBuild",old.release_.at("build")},{"previousVersion",old.release_.at("version")},{"build",old.release_.at("build")},
        {"previousSequence",old.resourceSequence_},{"sequence",old.resourceSequence_+1},{"version",version},{"files",records}};
    auto plain=bytes(manifest.dump());SecretScope<Bytes>wipePlain(plain);require(plain.size()<=resource_overlay::maximumManifest,"Resource update manifest exceeds limit");
    auto head=resource_overlay::header("BTWRU004",plain.size()+16);
    auto cipher=btw::encryptGcm(image,Bytes(head.begin()+16,head.end()),plain,resource_overlay::associated(head,old.uuid_));
    if(append) {
        // Payload is durable first. The ordinary reader ignores this tail until
        // the authenticated commit below is complete. Validate only changed data.
        output->sync();
        Container check(output,old.credentials_);
        require(check.journalEnd_==old.journalEnd_ && check.release()==old.release(),
                "Installed release changed during private append");
        check.loadResourceCommit(plain,pending);
        require(check.releaseInfo().at("version")==version,"Invalid resource update commit");
        Bytes buffer(packChunk);SecretScope<Bytes>wipeBuffer(buffer);uint64_t checked=0;
        for(const auto&item:records){
            const auto&record=item.at("record");const auto path=record.at("path").get<std::string>();
            const auto size=record.at("size").get<uint64_t>();Digest whole;
            for(uint64_t at=0;at<size;){
                const auto count=size_t(std::min<uint64_t>(size-at,buffer.size()));
                require(check.readAt(path,at,buffer.data(),count)==count,"Truncated resource readback");
                whole.add(buffer.data(),count);at+=count;checked+=count;
                if(progress)progress({"verify",path,checked,layout.total});
            }
            require(hex(whole.finish())==record.at("sha256"),"Resource readback hash mismatch");
        }
        checkZip();
        require(output->size()==written,"Private update tail changed before commit");
        if(progress)progress({"append-commit","BTW.btw",0,1});
        // No cancellation or fallible serialization after the durable commit.
        output->write(written,head);output->write(written+head.size(),cipher);output->sync();
        return;
    }
    output->write(written,head);written+=head.size();output->write(written,cipher);output->sync();
    require(old.storage_->size()==old.observedLength_,"Container changed before validation");
    Container check(output,old.credentials_);require(check.releaseInfo().at("version")==version,"Resource version was not committed");
    check.verifyAll([](const auto&){},progress);output->sync();
    require(old.storage_->size()==old.observedLength_,"Container changed during verification");
}
}
