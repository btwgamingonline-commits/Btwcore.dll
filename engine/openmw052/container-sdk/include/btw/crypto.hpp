#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace btw {
using Bytes = std::vector<unsigned char>;
using Key = std::array<unsigned char, 32>;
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
// One key/session per container; callers serialize decrypt(). No raw-key accessor.
// Authentication is still completed separately for every independent GCM block.
class GcmDecryptor {
    struct Impl;
    std::unique_ptr<Impl> impl_;
  public:
    explicit GcmDecryptor(const Key &key);
    ~GcmDecryptor();
    GcmDecryptor(const GcmDecryptor &) = delete;
    GcmDecryptor &operator=(const GcmDecryptor &) = delete;
    Bytes decrypt(const Bytes &nonce, const Bytes &ciphertext, const Bytes &aad);
};
Bytes encryptGcm(const Key &key, const Bytes &nonce, const Bytes &plaintext, const Bytes &aad);
Bytes randomBytes(size_t count);
void erase(void *data, size_t size) noexcept;
} // namespace btw
