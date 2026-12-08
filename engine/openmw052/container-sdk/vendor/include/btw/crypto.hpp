#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace btw {
using Bytes = std::vector<unsigned char>;
using Key = std::array<unsigned char, 32>;
// Keep a typed authentication failure so callers can report the affected
// container phase without guessing from unrelated error strings.
class AuthenticationError final : public std::runtime_error {
public:
    AuthenticationError():std::runtime_error("Wrong key or damaged encrypted block") {}
    explicit AuthenticationError(const char *phase):std::runtime_error(std::string("AES-GCM authentication failed [")+phase+"]") {}
};
struct PublicKey {
    Bytes modulus;
    Bytes exponent;
};
std::string hex(const unsigned char *data, size_t size);
Bytes unhex(const std::string &value);
Bytes sha256(const Bytes &data);
Bytes sha256Prefix(const std::filesystem::path &path,uint64_t length,const Bytes &suffix);
std::string sha256File(const std::filesystem::path &path);
PublicKey loadPublicKey(const std::filesystem::path &path);
bool verifySignature(const PublicKey &key, const Bytes &data, const Bytes &signature);
Bytes decryptGcm(const Key &key, const Bytes &nonce, const Bytes &ciphertext, const Bytes &aad);
Bytes encryptGcm(const Key &key, const Bytes &nonce, const Bytes &plaintext, const Bytes &aad);
// Reusable per-reader GCM context. Caller serializes access; no retained raw Key.
class GcmReader final {
    struct Impl;
    std::unique_ptr<Impl> impl_;
public:
    explicit GcmReader(const Key &);
    ~GcmReader();
    GcmReader(const GcmReader &) = delete;
    GcmReader &operator=(const GcmReader &) = delete;
    Bytes decrypt(const Bytes &nonce,const Bytes &ciphertext,const Bytes &aad);
};
Bytes randomBytes(size_t count);
void erase(void *data, size_t size) noexcept;
} // namespace btw
