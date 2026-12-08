#pragma once
#include "common.hpp"
#include "secret_memory.hpp"

namespace app {
inline bool canonicalHex(const json &v, size_t count) {
    if (!v.is_string()) return false;
    const auto &s = v.get_ref<const std::string &>();
    return s.size() == count && std::all_of(s.begin(), s.end(), [](unsigned char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
    });
}
inline void validateCryptoIdentity(const json &value, bool withSecret = true) {
    require(value.contains("cryptoScheme") && value.at("cryptoScheme") == "BTW-KEY-2"
            && value.contains("keyEpoch") && value.at("keyEpoch").is_number_unsigned()
            && value.at("keyEpoch").get<uint64_t>() > 0
            && value.contains("keyId") && canonicalHex(value.at("keyId"), 32),
            "Protection 0.6.0 requires a new project and repacked EXE + BTW.btw; old keys are not supported");
    if (withSecret) {
        require(value.contains("contentRoot") && canonicalHex(value.at("contentRoot"), 64), "Invalid project content key");
        auto root = btw::unhex(value.at("contentRoot").get_ref<const std::string &>());
        SecretScope<Bytes> wipeRoot(root);
        require(std::any_of(root.begin(), root.end(), [](unsigned char c) { return c != 0; }), "Empty project content key");
        const auto id = hex(btw::sha256(root)).substr(0, 32);
        require(id == value.at("keyId"), "Project content key does not match key identity; repack to rotate");
    }
}
inline void copyCryptoIdentity(json &to, const json &from, bool withSecret = false) {
    validateCryptoIdentity(from, withSecret);
    for (auto key : {"cryptoScheme", "keyEpoch", "keyId"}) to[key] = from.at(key);
    if (withSecret) to["contentRoot"] = from.at("contentRoot");
}
inline void matchCryptoIdentity(const json &release, const json &boot) {
    validateCryptoIdentity(release, false);
    for (auto key : {"cryptoScheme", "keyEpoch", "keyId"})
        require(release.at(key) == boot.at(key), "Update protection key differs; replace paired EXE + BTW.btw after repacking");
}
}
