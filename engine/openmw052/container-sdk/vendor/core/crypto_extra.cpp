#include "common.hpp"
#include "secret_memory.hpp"
#include <cstring>
#ifdef _WIN32
#include <windows.h>
#include <bcrypt.h>
#else
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/rsa.h>
#include <openssl/core_names.h>
#include <openssl/params.h>
#endif
namespace app {
#ifdef _WIN32
static void ok(NTSTATUS s) {
    require(s >= 0, "Windows CNG: " + std::to_string(static_cast<uint32_t>(s)));
}
struct Alg {
    BCRYPT_ALG_HANDLE h{};
    Alg(LPCWSTR name, ULONG flags = 0) {
        ok(BCryptOpenAlgorithmProvider(&h, name, nullptr, flags));
    }~Alg() {
        if (h)
            BCryptCloseAlgorithmProvider(h, 0);
    }
};
struct Digest::Impl {
    Alg alg;
    Bytes object;
    BCRYPT_HASH_HANDLE h{};
    ULONG length{};
    template<class T> Impl(bool sha1, const T &key): alg(sha1 ? BCRYPT_SHA1_ALGORITHM : BCRYPT_SHA256_ALGORITHM,
                                               key.empty() ? 0 : BCRYPT_ALG_HANDLE_HMAC_FLAG) {
        ULONG size, n;
        ok(BCryptGetProperty(alg.h, BCRYPT_OBJECT_LENGTH, reinterpret_cast<PUCHAR>(&size), 4, &n, 0));
        ok(BCryptGetProperty(alg.h, BCRYPT_HASH_LENGTH, reinterpret_cast<PUCHAR>(&length), 4, &n, 0));
        object.resize(size);
        ok(BCryptCreateHash(alg.h, &h, object.data(), size, const_cast<PUCHAR>(key.data()), key.size(), 0));
    }~Impl() {
        if (h)
            BCryptDestroyHash(h);
        btw::erase(object.data(), object.size());
    }
};
void Digest::add(const unsigned char *b, size_t n) {
    if (n)
        ok(BCryptHashData(p->h, const_cast<PUCHAR>(b), static_cast<ULONG>(n), 0));
}
Bytes Digest::finish() {
    Bytes r(p->length);
    ok(BCryptFinishHash(p->h, r.data(), r.size(), 0));
    return r;
}
struct Counter::Impl {
    Alg alg{BCRYPT_AES_ALGORITHM};
    BCRYPT_KEY_HANDLE key{};
    Bytes object;
    uint64_t count = 1;
    Impl(const Bytes &k) {
        require(k.size() == 32, "AES key size");
        ok(BCryptSetProperty(alg.h, BCRYPT_CHAINING_MODE,
                             reinterpret_cast<PUCHAR>(const_cast<wchar_t *>(BCRYPT_CHAIN_MODE_ECB)), sizeof(BCRYPT_CHAIN_MODE_ECB), 0));
        ULONG n, len;
        ok(BCryptGetProperty(alg.h, BCRYPT_OBJECT_LENGTH, reinterpret_cast<PUCHAR>(&len), 4, &n, 0));
        object.resize(len);
        ok(BCryptGenerateSymmetricKey(alg.h, &key, object.data(), len, const_cast<PUCHAR>(k.data()), 32, 0));
    }~Impl() {
        if (key)
            BCryptDestroyKey(key);
        btw::erase(object.data(), object.size());
    }
};
void Counter::xorData(unsigned char *b, size_t n) {
    size_t padded = (n + 15) & ~size_t(15);
    Bytes counters(padded), mask(padded);
    SecretScope<Bytes> wipeMask(mask);
    for (size_t x = 0; x < padded; x += 16) {
        uint64_t v = p->count++;
        for (int i = 0; i < 8; i++)
            counters[x + i] = static_cast<unsigned char>(v >> (8 * i));
    }
    ULONG out;
    ok(BCryptEncrypt(p->key, counters.data(), padded, nullptr, nullptr, 0, mask.data(), padded, &out, 0));
    require(out == padded, "AES output size");
    for (size_t x = 0; x < n; x++)
        b[x] ^= mask[x];
    btw::erase(mask.data(), mask.size());
}
Bytes derive(const std::string &pass, const Bytes &salt) {
    Alg a(BCRYPT_SHA1_ALGORITHM, BCRYPT_ALG_HANDLE_HMAC_FLAG);
    Bytes out(66);
    ok(BCryptDeriveKeyPBKDF2(a.h, reinterpret_cast<PUCHAR>(const_cast<char *>(pass.data())), pass.size(),
                             const_cast<PUCHAR>(salt.data()), salt.size(), 1000, out.data(), 66, 0));
    return out;
}
Keys keypair() {
    Alg a(BCRYPT_RSA_ALGORITHM);
    BCRYPT_KEY_HANDLE k{};
    ok(BCryptGenerateKeyPair(a.h, &k, 3072, 0));
    try {
        ok(BCryptFinalizeKeyPair(k, 0));
        ULONG size;
        ok(BCryptExportKey(k, nullptr, BCRYPT_RSAFULLPRIVATE_BLOB, nullptr, 0, &size, 0));
        Bytes priv(size);
        ok(BCryptExportKey(k, nullptr, BCRYPT_RSAFULLPRIVATE_BLOB, priv.data(), size, &size, 0));
        ok(BCryptExportKey(k, nullptr, BCRYPT_RSAPUBLIC_BLOB, nullptr, 0, &size, 0));
        Bytes pub(size);
        ok(BCryptExportKey(k, nullptr, BCRYPT_RSAPUBLIC_BLOB, pub.data(), size, &size, 0));
        auto *h = reinterpret_cast<BCRYPT_RSAKEY_BLOB *>(pub.data());
        require(h->BitLength == 3072 && h->cbPublicExp == 3 && h->cbModulus == 384, "RSA key parameters");
        Keys r{json{{"modulus", btw::hex(pub.data() + sizeof(*h) + 3, 384)}, {"exponent", "010001"}}, hex(priv)};
        btw::erase(priv.data(), priv.size());
        BCryptDestroyKey(k);
        return r;
    } catch (...) {
        BCryptDestroyKey(k);
        throw;
    }
}
Bytes signData(const std::string &privateKey, const Bytes &data) {
    Alg a(BCRYPT_RSA_ALGORITHM);
    BCRYPT_KEY_HANDLE k{};
    Bytes blob = btw::unhex(privateKey);
    ok(BCryptImportKeyPair(a.h, nullptr, BCRYPT_RSAFULLPRIVATE_BLOB, &k, blob.data(), blob.size(), 0));
    btw::erase(blob.data(), blob.size());
    auto digest = btw::sha256(data);
    BCRYPT_PSS_PADDING_INFO info{BCRYPT_SHA256_ALGORITHM, 32};
    Bytes out(384);
    ULONG n;
    auto status = BCryptSignHash(k, &info, digest.data(), 32, out.data(), out.size(), &n, BCRYPT_PAD_PSS);
    BCryptDestroyKey(k);
    ok(status);
    require(n == 384, "RSA signature size");
    return out;
}
#else
struct Digest::Impl {
    std::unique_ptr<EVP_MD_CTX,decltype(&EVP_MD_CTX_free)> h{nullptr,EVP_MD_CTX_free};
    std::unique_ptr<EVP_MAC,decltype(&EVP_MAC_free)> method{nullptr,EVP_MAC_free};
    std::unique_ptr<EVP_MAC_CTX,decltype(&EVP_MAC_CTX_free)> keyed{nullptr,EVP_MAC_CTX_free};
    bool mac;
    template<class T> Impl(bool sha1,const T &key):mac(!key.empty()) {
        if(mac) {
            // Initialize HMAC directly; do not retain a separate raw-key EVP_PKEY.
            method.reset(EVP_MAC_fetch(nullptr,"HMAC",nullptr));
            require(bool(method),"HMAC method allocation failed");
            keyed.reset(EVP_MAC_CTX_new(method.get()));
            const char *digest=sha1?"SHA1":"SHA256";
            OSSL_PARAM parameters[]={OSSL_PARAM_construct_utf8_string(OSSL_MAC_PARAM_DIGEST,const_cast<char*>(digest),0),OSSL_PARAM_construct_end()};
            require(keyed&&EVP_MAC_init(keyed.get(),key.data(),key.size(),parameters)==1,"HMAC init");
        } else {
            h.reset(EVP_MD_CTX_new());
            require(h&&EVP_DigestInit_ex(h.get(),sha1?EVP_sha1():EVP_sha256(),nullptr)==1,"Hash init");
        }
    }
};
void Digest::add(const unsigned char *bytes,size_t size) {
    require((p->mac?EVP_MAC_update(p->keyed.get(),bytes,size):EVP_DigestUpdate(p->h.get(),bytes,size))==1,"Hash update");
}
Bytes Digest::finish() {
    Bytes output(32);
    if(p->mac) {
        size_t count=output.size();
        require(EVP_MAC_final(p->keyed.get(),output.data(),&count,output.size())==1,"HMAC final");
        output.resize(count);
    } else {
        unsigned count=0;require(EVP_DigestFinal_ex(p->h.get(),output.data(),&count)==1,"Hash final");output.resize(count);
    }
    return output;
}
struct Counter::Impl {
    std::unique_ptr<EVP_CIPHER_CTX,decltype(&EVP_CIPHER_CTX_free)> h{EVP_CIPHER_CTX_new(),EVP_CIPHER_CTX_free};
    uint64_t count = 1;
    Impl(const Bytes &k) {
        require(h && k.size() == 32 && EVP_EncryptInit_ex(h.get(), EVP_aes_256_ecb(), nullptr, k.data(), nullptr) == 1, "AES init");
        EVP_CIPHER_CTX_set_padding(h.get(), 0);
    }
};
void Counter::xorData(unsigned char *b, size_t n) {
    size_t padded = (n + 15) & ~size_t(15);
    Bytes counters(padded), mask(padded + 16);
    SecretScope<Bytes> wipeMask(mask);
    for (size_t x = 0; x < padded; x += 16) {
        uint64_t v = p->count++;
        for (int i = 0; i < 8; i++)
            counters[x + i] = static_cast<unsigned char>(v >> (8 * i));
    }
    int out;
    require(EVP_EncryptUpdate(p->h.get(), mask.data(), &out, counters.data(), padded) == 1
            && static_cast<size_t>(out) == padded, "AES update");
    for (size_t x = 0; x < n; x++)
        b[x] ^= mask[x];
    btw::erase(mask.data(), mask.size());
}
Bytes derive(const std::string &pass, const Bytes &salt) {
    Bytes out(66);
    require(PKCS5_PBKDF2_HMAC_SHA1(pass.data(), pass.size(), salt.data(), salt.size(), 1000, 66, out.data()) == 1,
            "PBKDF2");
    return out;
}
Keys keypair() {
    EVP_PKEY_CTX *c = EVP_PKEY_CTX_new_id(EVP_PKEY_RSA, nullptr);
    require(c != nullptr, "RSA ctx");
    EVP_PKEY *k = nullptr;
    int r = EVP_PKEY_keygen_init(c);
    r = r > 0 ? EVP_PKEY_CTX_set_rsa_keygen_bits(c, 3072) : r;
    r = r > 0 ? EVP_PKEY_keygen(c, &k) : r;
    EVP_PKEY_CTX_free(c);
    require(r > 0, "RSA generate");
    BIO *b = BIO_new(BIO_s_mem());
    PEM_write_bio_PrivateKey(b, k, nullptr, nullptr, 0, nullptr, nullptr);
    char *data;
    long n = BIO_get_mem_data(b, &data);
    std::string priv(data, n);
    BIO_free(b);
    BIGNUM *mod = nullptr;
    EVP_PKEY_get_bn_param(k, OSSL_PKEY_PARAM_RSA_N, &mod);
    Bytes m(384);
    BN_bn2binpad(mod, m.data(), m.size());
    BN_free(mod);
    EVP_PKEY_free(k);
    return {json{{"modulus", hex(m)}, {"exponent", "010001"}}, priv};
}
Bytes signData(const std::string &priv, const Bytes &data) {
    BIO *b = BIO_new_mem_buf(priv.data(), priv.size());
    EVP_PKEY *k = PEM_read_bio_PrivateKey(b, nullptr, nullptr, nullptr);
    BIO_free(b);
    require(k != nullptr, "RSA private PEM");
    EVP_MD_CTX *c = EVP_MD_CTX_new();
    EVP_PKEY_CTX *pc = nullptr;
    int r = EVP_DigestSignInit(c, &pc, EVP_sha256(), nullptr, k);
    r = r > 0 ? EVP_PKEY_CTX_set_rsa_padding(pc, RSA_PKCS1_PSS_PADDING) : r;
    r = r > 0 ? EVP_PKEY_CTX_set_rsa_pss_saltlen(pc, 32) : r;
    Bytes sig(384);
    size_t n = sig.size();
    r = r > 0 ? EVP_DigestSign(c, sig.data(), &n, data.data(), data.size()) : r;
    EVP_MD_CTX_free(c);
    EVP_PKEY_free(k);
    require(r > 0 && n == 384, "RSA sign");
    return sig;
}
#endif
Digest::Digest(bool sha1, const Bytes &mac): p(new Impl(sha1, mac)) {} Digest::~Digest() = default;
Digest::Digest(bool sha1, const Key &mac): p(new Impl(sha1, mac)) {}
Counter::Counter(const Bytes &k): p(new Impl(k)) {} Counter::~Counter() = default;
}
