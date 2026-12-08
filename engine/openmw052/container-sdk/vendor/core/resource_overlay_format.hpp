#pragma once
#include "common.hpp"
#include <cstring>

namespace app::resource_overlay {
inline constexpr uint64_t maximumTail = 1ull << 40;
inline constexpr uint64_t maximumManifest = 64ull * 1024 * 1024;
inline constexpr uint64_t maximumUpdate = 100ull * 1024 * 1024 * 1024;
inline uint64_t number(const Bytes &b, size_t at, size_t count) {
    require(count <= 8 && at <= b.size() && count <= b.size() - at, "Truncated resource update record");
    uint64_t value = 0;
    for (size_t i=0;i<count;++i) value |= uint64_t(b[at+i]) << (8*i);
    return value;
}
inline void put(Bytes &b, uint64_t value, unsigned count) {
    for (unsigned i=0;i<count;++i) b.push_back(static_cast<unsigned char>(value >> (8*i)));
}
inline bool marker(const Bytes &b, const char *value) {
    return b.size() >= 8 && std::memcmp(b.data(),value,8)==0;
}
inline Bytes header(const char *marker, uint64_t size) {
    Bytes out(marker,marker+8); put(out,size,8);
    auto nonce=btw::randomBytes(12);out.insert(out.end(),nonce.begin(),nonce.end());return out;
}
inline Bytes associated(const Bytes &head,const Bytes &uuid) {
    auto result=head;result.insert(result.end(),uuid.begin(),uuid.end());return result;
}
}
