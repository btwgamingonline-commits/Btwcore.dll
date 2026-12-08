#pragma once
#include "btw/crypto.hpp"
#include <type_traits>
namespace app {
// Member destruction also runs when an owning constructor fails.
struct SecretKey final {
    btw::Key value{};
    ~SecretKey() noexcept { btw::erase(value.data(),value.size()); }
    SecretKey() = default;
    SecretKey(const SecretKey &) = delete;
    SecretKey &operator=(const SecretKey &) = delete;
};
// Wipe even if authentication, allocation, or JSON parsing throws.
template<class T> class SecretScope {
    T &value_;
public:
    explicit SecretScope(T &v) noexcept : value_(v) {}
    ~SecretScope() { btw::erase(value_.data(), value_.size() * sizeof(value_[0])); }
    SecretScope(const SecretScope &) = delete;
    SecretScope &operator=(const SecretScope &) = delete;
};
// Scalar/aggregate scratch must also be wiped when a decode operation throws.
// This only covers owned storage; it cannot promise to erase compiler registers
// or copies retained by the platform cryptography implementation.
template<class T> class SecretValueScope {
    static_assert(std::is_trivially_copyable<T>::value, "Secret scratch must be trivially copyable");
    T &value_;
public:
    explicit SecretValueScope(T &value) noexcept : value_(value) {}
    ~SecretValueScope() noexcept { btw::erase(&value_, sizeof(value_)); }
    SecretValueScope(const SecretValueScope &) = delete;
    SecretValueScope &operator=(const SecretValueScope &) = delete;
};
}
