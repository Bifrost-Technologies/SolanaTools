#pragma once

#include <array>
#include <cstdint>
#include <string_view>
#include <string>
#include <vector>

#include "private_key.hpp"
#include "public_key.hpp"

namespace solanatools {
namespace wallet {

class Account {
public:
    static constexpr std::size_t public_key_length = 32;
    static constexpr std::size_t secret_key_length = 64;

    Account();
    Account(const std::string& private_key, const std::string& public_key);
    Account(const std::vector<std::uint8_t>& private_key, const std::vector<std::uint8_t>& public_key);
    Account(const std::array<std::uint8_t, secret_key_length>& private_key, const std::array<std::uint8_t, public_key_length>& public_key);

    static Account generate();
    static Account from_seed(const std::array<std::uint8_t, public_key_length>& seed);
    static Account from_secret_key(const std::array<std::uint8_t, secret_key_length>& secret_key);
    static Account from_secret_key_base58(const std::string& secret_key);
    static std::vector<Account> import_many(const std::vector<std::string>& keys);
    static std::vector<Account> import_many(const std::vector<std::vector<std::uint8_t>>& keys);

    [[nodiscard]] const PrivateKey& private_key() const noexcept;
    [[nodiscard]] const PublicKey& public_key() const noexcept;
    [[nodiscard]] const std::array<std::uint8_t, secret_key_length>& secret_key() const noexcept;
    [[nodiscard]] std::string secret_key_base58() const;

    [[nodiscard]] std::vector<std::uint8_t> sign(const std::vector<std::uint8_t>& message) const;
    [[nodiscard]] bool verify(const std::vector<std::uint8_t>& message, const std::vector<std::uint8_t>& signature) const;

private:
    Account(std::array<std::uint8_t, secret_key_length> secret_key, PublicKey public_key);

    PrivateKey private_key_{};
    PublicKey public_key_{};
};

} // namespace wallet
} // namespace solanatools