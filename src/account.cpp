#include "../include/solanatools/wallet/account.hpp"

#include <stdexcept>

#include <sodium.h>

#include "../include/solanatools/core/base58.hpp"

namespace solanatools {
namespace wallet {
namespace {

void ensure_sodium() {
    static const int initialized = sodium_init();
    if (initialized < 0) {
        throw std::runtime_error("failed to initialize libsodium");
    }
}

} // namespace

Account::Account()
        : Account(generate()) {
}

Account::Account(const std::string& private_key, const std::string& public_key)
        : private_key_(private_key),
            public_key_(public_key) {
}

Account::Account(const std::vector<std::uint8_t>& private_key, const std::vector<std::uint8_t>& public_key)
        : private_key_(private_key),
            public_key_(public_key) {
}

Account::Account(
        const std::array<std::uint8_t, secret_key_length>& private_key,
        const std::array<std::uint8_t, public_key_length>& public_key)
        : private_key_(private_key),
            public_key_(public_key) {
}

Account::Account(std::array<std::uint8_t, secret_key_length> secret_key, PublicKey public_key)
    : private_key_(secret_key),
      public_key_(std::move(public_key)) {
}

Account Account::generate() {
    ensure_sodium();
    std::array<std::uint8_t, public_key_length> public_key_bytes{};
    std::array<std::uint8_t, secret_key_length> secret_key_bytes{};

    crypto_sign_keypair(public_key_bytes.data(), secret_key_bytes.data());
    return Account(secret_key_bytes, PublicKey(public_key_bytes));
}

Account Account::from_seed(const std::array<std::uint8_t, public_key_length>& seed) {
    ensure_sodium();
    std::array<std::uint8_t, public_key_length> public_key_bytes{};
    std::array<std::uint8_t, secret_key_length> secret_key_bytes{};

    crypto_sign_seed_keypair(public_key_bytes.data(), secret_key_bytes.data(), seed.data());
    return Account(secret_key_bytes, PublicKey(public_key_bytes));
}

Account Account::from_secret_key(const std::array<std::uint8_t, secret_key_length>& secret_key) {
    std::array<std::uint8_t, public_key_length> public_key_bytes{};
    std::copy(
        secret_key.begin() + static_cast<std::ptrdiff_t>(public_key_length),
        secret_key.end(),
        public_key_bytes.begin());
    return Account(secret_key, PublicKey(public_key_bytes));
}

Account Account::from_secret_key_base58(const std::string& secret_key) {
    ensure_sodium();
    const auto decoded = solanatools::core::base58_decode(secret_key);
    if (decoded.size() != secret_key_length) {
        throw std::invalid_argument("secret key must decode to 64 bytes");
    }

    std::array<std::uint8_t, secret_key_length> secret_key_bytes{};
    std::copy(decoded.begin(), decoded.end(), secret_key_bytes.begin());
    return from_secret_key(secret_key_bytes);
}

std::vector<Account> Account::import_many(const std::vector<std::string>& keys) {
    std::vector<Account> accounts;
    accounts.reserve(keys.size());
    for (const auto& key : keys) {
        accounts.push_back(from_secret_key_base58(key));
    }
    return accounts;
}

std::vector<Account> Account::import_many(const std::vector<std::vector<std::uint8_t>>& keys) {
    std::vector<Account> accounts;
    accounts.reserve(keys.size());
    for (const auto& key : keys) {
        if (key.size() != secret_key_length) {
            throw std::invalid_argument("secret key must be 64 bytes");
        }
        std::array<std::uint8_t, secret_key_length> secret_key_bytes{};
        std::copy(key.begin(), key.end(), secret_key_bytes.begin());
        accounts.push_back(from_secret_key(secret_key_bytes));
    }
    return accounts;
}

const PrivateKey& Account::private_key() const noexcept {
    return private_key_;
}

const PublicKey& Account::public_key() const noexcept {
    return public_key_;
}

const std::array<std::uint8_t, Account::secret_key_length>& Account::secret_key() const noexcept {
    return private_key_.bytes();
}

std::string Account::secret_key_base58() const {
    return private_key_.to_base58();
}

std::vector<std::uint8_t> Account::sign(const std::vector<std::uint8_t>& message) const {
    return private_key_.sign(message);
}

bool Account::verify(const std::vector<std::uint8_t>& message, const std::vector<std::uint8_t>& signature) const {
    ensure_sodium();
    if (signature.size() != crypto_sign_BYTES) {
        return false;
    }
    return crypto_sign_verify_detached(signature.data(), message.data(), message.size(), public_key_.bytes().data()) == 0;
}

} // namespace wallet
} // namespace solanatools