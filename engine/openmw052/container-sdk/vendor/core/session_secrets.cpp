#include "session_secrets.hpp"
#include "container.hpp"
#include "secret_memory.hpp"
#include "crypto_identity.hpp"

namespace app {
void wipeJsonStrings(json &value) noexcept {
    try {
        if(value.is_string()) {
            auto &text=value.get_ref<std::string &>();
            btw::erase(text.data(),text.size());
        } else if(value.is_object() || value.is_array()) {
            for(auto &item:value)wipeJsonStrings(item);
        }
    } catch(...) { /* Destructors never replace the original failure. */ }
}
SessionSecrets::Ptr SessionSecrets::consume(json binding) {
    SecretJsonScope wipeBinding(binding);
    auto result=std::shared_ptr<SessionSecrets>(new SessionSecrets);
    auto content=contentKey(binding);SecretScope<Key> wipeContent(content);
    require(canonicalHex(binding.at("zipPassword"),64),"Invalid ZIP key");
    auto zip=btw::unhex(binding.at("zipPassword").get_ref<const std::string &>());
    SecretScope<Bytes> wipeZip(zip);
    auto mask=btw::randomBytes(result->mask_.size());SecretScope<Bytes> wipeMask(mask);
    std::copy(mask.begin(),mask.end(),result->mask_.begin());
    for(size_t i=0;i<32;++i) {
        result->masked_[i]=content[i]^result->mask_[i];
        result->masked_[32+i]=zip[i]^result->mask_[32+i];
    }
    for(const auto *field:{"contentRoot","zipPassword"}) {
        wipeJsonStrings(binding.at(field));binding.erase(field);
    }
    result->config_=std::move(binding);
    return result;
}
SessionSecrets::~SessionSecrets() noexcept {
    btw::erase(masked_.data(),masked_.size());btw::erase(mask_.data(),mask_.size());
}
void SessionSecrets::imageKey(const Bytes &uuid,Key &destination) const {
    require(uuid.size()==16,"Invalid image identity");
    Key content{};SecretScope<Key> wipeContent(content);
    for(size_t i=0;i<content.size();++i)content[i]=masked_[i]^mask_[i];
    Digest hash(false,content);
    const auto domain=bytes("BTW image v3");
    hash.add(domain.data(),domain.size());hash.add(uuid.data(),uuid.size());
    auto digest=hash.finish();SecretScope<Bytes> wipeDigest(digest);
    require(digest.size()==destination.size(),"Invalid image key size");
    std::copy(digest.begin(),digest.end(),destination.begin());
}
ZipPassword::ZipPassword(const SessionSecrets &secrets):value_(64,'\0') {
    static constexpr char digits[]="0123456789abcdef";
    for(size_t i=0;i<32;++i) {
        const unsigned char byte=secrets.masked_[32+i]^secrets.mask_[32+i];
        value_[i*2]=digits[byte>>4];value_[i*2+1]=digits[byte&15];
    }
}
ZipPassword::~ZipPassword() noexcept { btw::erase(value_.data(),value_.size()); }
}
