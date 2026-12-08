#include "btw/crypto.hpp"
#include "json.hpp"
#include <climits>
#include <algorithm>
#include <cstring>
#include <fstream>
#include <limits>
#include <memory>
#include <stdexcept>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <bcrypt.h>
#else
#include <openssl/core_names.h>
#include <openssl/evp.h>
#include <openssl/param_build.h>
#include <openssl/rsa.h>
#include <openssl/rand.h>
#endif

namespace btw {
void erase(void *ptr, size_t n) noexcept {
    volatile unsigned char *p = static_cast<volatile unsigned char *>(ptr);
    while (n--)
        *p++ = 0;
}
std::string hex(const unsigned char *p, size_t n) {
    static const char *digits = "0123456789abcdef";
    std::string s;
    s.reserve(n * 2);
    for (size_t i = 0; i < n; ++i) {
        s += digits[p[i] >> 4];
        s += digits[p[i] & 15];
    }
    return s;
}
Bytes unhex(const std::string &s) {
    if (s.size() % 2)
        throw std::runtime_error("Invalid hex length");
    auto digit = [](char c) -> unsigned char {
        if (c >= '0' && c <= '9')
            return c - '0';
        if (c >= 'a' && c <= 'f')
            return c - 'a' + 10;
        if (c >= 'A' && c <= 'F')
            return c - 'A' + 10;
        throw std::runtime_error("Invalid hex character");
    };
    Bytes b(s.size() / 2);
    for (size_t i = 0; i < b.size(); ++i)
        b[i] = (digit(s[2 * i]) << 4) | digit(s[2 * i + 1]);
    return b;
}
PublicKey loadPublicKey(const std::filesystem::path &p) {
    if (std::filesystem::file_size(p) > 4096)
        throw std::runtime_error("Publisher key too large");
    std::ifstream f(p);
    nlohmann::json j;
    f >> j;
    if (j.at("algorithm") != "RSA-PSS-SHA256" || j.at("bits") != 3072)
        throw std::runtime_error("Unsupported publisher key");
    PublicKey k{unhex(j.at("modulus").get<std::string>()), unhex(j.at("exponent").get<std::string>())};
    if (k.modulus.size() != 384 || k.exponent != Bytes{1, 0, 1})
        throw std::runtime_error("Invalid publisher key");
    return k;
}
#ifdef _WIN32
static void check(NTSTATUS status) {
    if (status < 0)
        throw std::runtime_error("Windows cryptography failed");
}
struct Alg {
    BCRYPT_ALG_HANDLE handle{};
    Alg(LPCWSTR name) {
        check(BCryptOpenAlgorithmProvider(&handle, name, nullptr, 0));
    }
    ~Alg() {
        if (handle)
            BCryptCloseAlgorithmProvider(handle, 0);
    }
    Alg(const Alg &) = delete;
    Alg &operator=(const Alg &) = delete;
};
struct Hash {
    Alg algorithm{BCRYPT_SHA256_ALGORITHM};
    BCRYPT_HASH_HANDLE handle{};
    Hash() {
        check(BCryptCreateHash(algorithm.handle, &handle, nullptr, 0, nullptr, 0, 0));
    }
    ~Hash() {
        if (handle)
            BCryptDestroyHash(handle);
    }
    void update(const unsigned char *b, size_t n) {
        check(BCryptHashData(handle, const_cast<PUCHAR>(b), static_cast<ULONG>(n), 0));
    }
    Bytes finish() {
        Bytes r(32);
        check(BCryptFinishHash(handle, r.data(), 32, 0));
        return r;
    }
};
Bytes sha256(const Bytes &data) {
    Hash h;
    h.update(data.data(), data.size());
    return h.finish();
}
bool verifySignature(const PublicKey &key, const Bytes &data, const Bytes &signature) {
    if (key.modulus.size() != 384 || signature.size() != 384 || key.exponent != Bytes{1, 0, 1})
        return false;
    Alg a(BCRYPT_RSA_ALGORITHM);
    BCRYPT_KEY_HANDLE k{};
    BCRYPT_RSAKEY_BLOB head{BCRYPT_RSAPUBLIC_MAGIC, 3072, 3, 384, 0, 0};
    Bytes blob(sizeof(head));
    std::memcpy(blob.data(), &head, sizeof(head));
    blob.insert(blob.end(), key.exponent.begin(), key.exponent.end());
    blob.insert(blob.end(), key.modulus.begin(), key.modulus.end());
    check(BCryptImportKeyPair(a.handle, nullptr, BCRYPT_RSAPUBLIC_BLOB, &k, blob.data(),
                              static_cast<ULONG>(blob.size()), 0));
    auto hash = sha256(data);
    BCRYPT_PSS_PADDING_INFO info{BCRYPT_SHA256_ALGORITHM, 32};
    auto status = BCryptVerifySignature(k, &info, hash.data(), 32, const_cast<PUCHAR>(signature.data()), 384,
                                        BCRYPT_PAD_PSS);
    BCryptDestroyKey(k);
    return status >= 0;
}
Bytes decryptGcm(const Key &key, const Bytes &nonce, const Bytes &ciphertext, const Bytes &aad) {
    if (nonce.size() != 12 || ciphertext.size() < 16 || ciphertext.size() > UINT_MAX || aad.size() > UINT_MAX)
        throw std::runtime_error("Invalid encrypted block");
    Alg a(BCRYPT_AES_ALGORITHM);
    BCRYPT_KEY_HANDLE k{};
    check(BCryptSetProperty(a.handle, BCRYPT_CHAINING_MODE,
                            reinterpret_cast<PUCHAR>(const_cast<wchar_t *>(BCRYPT_CHAIN_MODE_GCM)),
                            sizeof(BCRYPT_CHAIN_MODE_GCM), 0));
    check(BCryptGenerateSymmetricKey(a.handle, &k, nullptr, 0, const_cast<PUCHAR>(key.data()), 32, 0));
    BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO info;
    BCRYPT_INIT_AUTH_MODE_INFO(info);
    info.pbNonce = const_cast<PUCHAR>(nonce.data());
    info.cbNonce = 12;
    info.pbAuthData = const_cast<PUCHAR>(aad.data());
    info.cbAuthData = static_cast<ULONG>(aad.size());
    info.pbTag = const_cast<PUCHAR>(ciphertext.data() + ciphertext.size() - 16);
    info.cbTag = 16;
    Bytes out(ciphertext.size() - 16);
    ULONG length{};
    unsigned char empty{};
    auto status = BCryptDecrypt(
                      k, const_cast<PUCHAR>(ciphertext.data()), static_cast<ULONG>(ciphertext.size() - 16), &info, nullptr,
                      0, out.empty() ? &empty : out.data(), static_cast<ULONG>(out.size()), &length, 0);
    BCryptDestroyKey(k);
    if (status < 0) {
        erase(out.data(), out.size());
        throw AuthenticationError();
    }
    out.resize(length);
    return out;
}
#else
struct Hash {
    EVP_MD_CTX *h = EVP_MD_CTX_new();
    Hash() {
        if (!h || EVP_DigestInit_ex(h, EVP_sha256(), nullptr) != 1)
            throw std::runtime_error("SHA256 init failed");
    }
    ~Hash() {
        EVP_MD_CTX_free(h);
    }
    void update(const unsigned char *p, size_t n) {
        if (EVP_DigestUpdate(h, p, n) != 1)
            throw std::runtime_error("SHA256 failed");
    }
    Bytes finish() {
        Bytes r(32);
        unsigned n;
        if (EVP_DigestFinal_ex(h, r.data(), &n) != 1)
            throw std::runtime_error("SHA256 failed");
        return r;
    }
};
Bytes sha256(const Bytes &data) {
    Hash h;
    h.update(data.data(), data.size());
    return h.finish();
}
bool verifySignature(const PublicKey &k, const Bytes &data, const Bytes &signature) {
    using BNPtr = std::unique_ptr<BIGNUM, decltype(&BN_free)>;
    BNPtr n(BN_bin2bn(k.modulus.data(), k.modulus.size(), nullptr), BN_free);
    BNPtr e(BN_bin2bn(k.exponent.data(), k.exponent.size(), nullptr), BN_free);
    auto builder = std::unique_ptr<OSSL_PARAM_BLD, decltype(&OSSL_PARAM_BLD_free)>(OSSL_PARAM_BLD_new(),
                   OSSL_PARAM_BLD_free);
    if (!n || !e || !builder || OSSL_PARAM_BLD_push_BN(builder.get(), OSSL_PKEY_PARAM_RSA_N, n.get()) != 1 ||
            OSSL_PARAM_BLD_push_BN(builder.get(), OSSL_PKEY_PARAM_RSA_E, e.get()) != 1)
        throw std::runtime_error("RSA key failed");
    auto params = std::unique_ptr<OSSL_PARAM, decltype(&OSSL_PARAM_free)>(
                      OSSL_PARAM_BLD_to_param(builder.get()), OSSL_PARAM_free);
    auto ctx = std::unique_ptr<EVP_PKEY_CTX, decltype(&EVP_PKEY_CTX_free)>(
                   EVP_PKEY_CTX_new_from_name(nullptr, "RSA", nullptr), EVP_PKEY_CTX_free);
    EVP_PKEY *raw{};
    if (!params || !ctx || EVP_PKEY_fromdata_init(ctx.get()) != 1 ||
            EVP_PKEY_fromdata(ctx.get(), &raw, EVP_PKEY_PUBLIC_KEY, params.get()) != 1)
        throw std::runtime_error("RSA import failed");
    auto key = std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)>(raw, EVP_PKEY_free);
    auto md = std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)>(EVP_MD_CTX_new(), EVP_MD_CTX_free);
    EVP_PKEY_CTX *pctx{};
    if (!md || EVP_DigestVerifyInit(md.get(), &pctx, EVP_sha256(), nullptr, key.get()) != 1 ||
            EVP_PKEY_CTX_set_rsa_padding(pctx, RSA_PKCS1_PSS_PADDING) != 1 ||
            EVP_PKEY_CTX_set_rsa_pss_saltlen(pctx, 32) != 1)
        throw std::runtime_error("RSA verification init failed");
    return EVP_DigestVerify(md.get(), signature.data(), signature.size(), data.data(), data.size()) == 1;
}
Bytes decryptGcm(const Key &key, const Bytes &nonce, const Bytes &cipher, const Bytes &aad) {
    if (nonce.size() != 12 || cipher.size() < 16 || cipher.size() > INT_MAX || aad.size() > INT_MAX)
        throw std::runtime_error("Invalid encrypted block");
    auto ctx = std::unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)>(EVP_CIPHER_CTX_new(),
               EVP_CIPHER_CTX_free);
    if (!ctx || EVP_DecryptInit_ex(ctx.get(), EVP_aes_256_gcm(), nullptr, key.data(), nonce.data()) != 1)
        throw std::runtime_error("AES init failed");
    int len{}, tail{};
    Bytes out(cipher.size() - 16 + 16);
    if (EVP_DecryptUpdate(ctx.get(), nullptr, &len, aad.data(), aad.size()) != 1 ||
            EVP_DecryptUpdate(ctx.get(), out.data(), &len, cipher.data(), cipher.size() - 16) != 1 ||
            EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_SET_TAG, 16,
                                const_cast<unsigned char *>(cipher.data() + cipher.size() - 16)) != 1 ||
            EVP_DecryptFinal_ex(ctx.get(), out.data() + len, &tail) != 1) {
        erase(out.data(), out.size());
        throw AuthenticationError();
    }
    out.resize(len + tail);
    return out;
}
#endif
#ifdef _WIN32
struct GcmReader::Impl {
    Key key;
    explicit Impl(const Key &value):key(value) {}
    ~Impl(){erase(key.data(),key.size());}
};
#else
struct GcmReader::Impl {
    std::unique_ptr<EVP_CIPHER_CTX,decltype(&EVP_CIPHER_CTX_free)> context{EVP_CIPHER_CTX_new(),EVP_CIPHER_CTX_free};
    explicit Impl(const Key &key) {
        if(!context || EVP_DecryptInit_ex(context.get(),EVP_aes_256_gcm(),nullptr,key.data(),nullptr)!=1)
            throw std::runtime_error("AES reader init failed");
    }
};
#endif
GcmReader::GcmReader(const Key &key):impl_(new Impl(key)) {}
GcmReader::~GcmReader() = default;
Bytes GcmReader::decrypt(const Bytes &nonce,const Bytes &cipher,const Bytes &aad) {
#ifdef _WIN32
    return decryptGcm(impl_->key,nonce,cipher,aad);
#else
    if(nonce.size()!=12 || cipher.size()<16 || cipher.size()>INT_MAX || aad.size()>INT_MAX)
        throw std::runtime_error("Invalid encrypted block");
    auto *ctx=impl_->context.get();
    if(EVP_DecryptInit_ex(ctx,nullptr,nullptr,nullptr,nonce.data())!=1)
        throw std::runtime_error("AES reader nonce init failed");
    int length=0,tail=0;Bytes output(cipher.size());
    if(EVP_DecryptUpdate(ctx,nullptr,&length,aad.data(),int(aad.size()))!=1 ||
       EVP_DecryptUpdate(ctx,output.data(),&length,cipher.data(),int(cipher.size()-16))!=1 ||
       EVP_CIPHER_CTX_ctrl(ctx,EVP_CTRL_GCM_SET_TAG,16,const_cast<unsigned char*>(cipher.data()+cipher.size()-16))!=1 ||
       EVP_DecryptFinal_ex(ctx,output.data()+length,&tail)!=1) {
        erase(output.data(),output.size());
        throw AuthenticationError();
    }
    output.resize(size_t(length+tail));return output;
#endif
}
Bytes randomBytes(size_t count) {
    if (count > INT_MAX)
        throw std::runtime_error("Random buffer too large");
    Bytes out(count);
#ifdef _WIN32
    if (BCryptGenRandom(nullptr, out.data(), static_cast<ULONG>(count), BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0)
        throw std::runtime_error("Random source failed");
#else
    if (count && RAND_bytes(out.data(), static_cast<int>(count)) != 1)
        throw std::runtime_error("Random source failed");
#endif
    return out;
}
Bytes encryptGcm(const Key &key, const Bytes &nonce, const Bytes &plain, const Bytes &aad) {
    if (nonce.size() != 12 || plain.size() > INT_MAX || aad.size() > INT_MAX)
        throw std::runtime_error("Invalid encryption parameters");
    Bytes out(plain.size() + 16);
#ifdef _WIN32
    Alg a(BCRYPT_AES_ALGORITHM);
    BCRYPT_KEY_HANDLE k {};
    check(BCryptSetProperty(a.handle, BCRYPT_CHAINING_MODE,
                            reinterpret_cast<PUCHAR>(const_cast<wchar_t *>(BCRYPT_CHAIN_MODE_GCM)), sizeof(BCRYPT_CHAIN_MODE_GCM), 0));
    check(BCryptGenerateSymmetricKey(a.handle, &k, nullptr, 0, const_cast<PUCHAR>(key.data()), 32, 0));
    BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO info;
    BCRYPT_INIT_AUTH_MODE_INFO(info);
    info.pbNonce = const_cast<PUCHAR>(nonce.data());
    info.cbNonce = 12;
    info.pbAuthData = const_cast<PUCHAR>(aad.data());
    info.cbAuthData = static_cast<ULONG>(aad.size());
    info.pbTag = out.data() + plain.size();
    info.cbTag = 16;
    ULONG written{};
    unsigned char empty{};
    auto status = BCryptEncrypt(k, plain.empty() ? &empty : const_cast<PUCHAR>(plain.data()),
                                static_cast<ULONG>(plain.size()),
                                &info, nullptr, 0, out.data(), static_cast<ULONG>(plain.size()), &written, 0);
    BCryptDestroyKey(k);
    check(status);
    if (written != plain.size())
        throw std::runtime_error("Invalid encryption result");
#else
    auto ctx = std::unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)>(EVP_CIPHER_CTX_new(), EVP_CIPHER_CTX_free);
    int len{}, tail{};
    if (!ctx || EVP_EncryptInit_ex(ctx.get(), EVP_aes_256_gcm(), nullptr, key.data(), nonce.data()) != 1 ||
            EVP_EncryptUpdate(ctx.get(), nullptr, &len, aad.data(), static_cast<int>(aad.size())) != 1 ||
            EVP_EncryptUpdate(ctx.get(), out.data(), &len, plain.data(), static_cast<int>(plain.size())) != 1 ||
            EVP_EncryptFinal_ex(ctx.get(), out.data() + len, &tail) != 1 ||
            EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_GET_TAG, 16, out.data() + plain.size()) != 1)
        throw std::runtime_error("Encryption failed");
#endif
    return out;
}
Bytes sha256Prefix(const std::filesystem::path &p, uint64_t length, const Bytes &suffix) {
    std::ifstream f(p, std::ios::binary);
    if (!f)
        throw std::runtime_error("Cannot open executable");
    Hash h;
    std::array<unsigned char, 262144> b;
    while (length) {
        auto n = static_cast<size_t>(std::min<uint64_t>(b.size(), length));
        if (!f.read(reinterpret_cast<char *>(b.data()), n))
            throw std::runtime_error("Truncated executable");
        h.update(b.data(), n);
        length -= n;
    }
    h.update(suffix.data(), suffix.size());
    return h.finish();
}
std::string sha256File(const std::filesystem::path &p) {
    std::ifstream f(p, std::ios::binary);
    if (!f)
        throw std::runtime_error("Cannot open file for hashing");
    Hash h;
    std::array<unsigned char, 262144> b;
    while (f) {
        f.read(reinterpret_cast<char *>(b.data()), b.size());
        h.update(b.data(), static_cast<size_t>(f.gcount()));
    }
    if (!f.eof())
        throw std::runtime_error("Cannot read file for hashing");
    auto out = h.finish();
    return hex(out.data(), out.size());
}
} // namespace btw
