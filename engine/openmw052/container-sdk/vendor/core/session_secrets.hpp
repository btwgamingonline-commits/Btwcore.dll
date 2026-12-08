#pragma once
#include "common.hpp"

namespace app {
// Explicit cleanup for owned JSON strings, including exceptional parse/validation paths.
void wipeJsonStrings(json &) noexcept;
class SecretJsonScope {
    json &value_;
public:
    explicit SecretJsonScope(json &value) noexcept : value_(value) {}
    ~SecretJsonScope() noexcept { wipeJsonStrings(value_); }
    SecretJsonScope(const SecretJsonScope &) = delete;
};

class SessionSecrets;
class ZipPassword final {
    std::string value_;
    explicit ZipPassword(const SessionSecrets &);
    friend class SessionSecrets;
public:
    ~ZipPassword() noexcept;
    ZipPassword(const ZipPassword &) = delete;
    ZipPassword &operator=(const ZipPassword &) = delete;
    const std::string &value() const noexcept { return value_; }
};

// One shared owner per open session. Raw contentRoot and hex ZIP password are
// discarded after validation; binary derived material has per-session XOR masks.
// Both masks are process memory, not hardware isolation or key revocation.
class SessionSecrets final {
    json config_;
    std::array<unsigned char,64> masked_{};
    std::array<unsigned char,64> mask_{};
    SessionSecrets() = default;
    friend class ZipPassword;
public:
    using Ptr = std::shared_ptr<const SessionSecrets>;
    static Ptr consume(json binding);
    ~SessionSecrets() noexcept;
    SessionSecrets(const SessionSecrets &) = delete;
    SessionSecrets &operator=(const SessionSecrets &) = delete;
    const json &config() const noexcept { return config_; }
    void imageKey(const Bytes &uuid, Key &destination) const;
    ZipPassword zipPassword() const { return ZipPassword(*this); }
};
}
