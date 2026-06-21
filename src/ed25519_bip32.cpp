#include "../include/solanatools/wallet/ed25519_bip32.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <stdexcept>

#include <sodium.h>

namespace solanatools {
namespace wallet {
namespace {

constexpr std::uint32_t hardened_offset = 0x80000000U;
constexpr const char* curve = "ed25519 seed";

void ensure_sodium() {
    static const int initialized = sodium_init();
    if (initialized < 0) {
        throw std::runtime_error("failed to initialize libsodium");
    }
}

DerivedKey hmac_sha512(const std::uint8_t* key, std::size_t key_size, const std::uint8_t* data, std::size_t data_size) {
    crypto_auth_hmacsha512_state state;
    std::array<unsigned char, crypto_auth_hmacsha512_BYTES> digest{};
    crypto_auth_hmacsha512_init(&state, key, key_size);
    crypto_auth_hmacsha512_update(&state, data, static_cast<unsigned long long>(data_size));
    crypto_auth_hmacsha512_final(&state, digest.data());

    DerivedKey derived;
    std::copy_n(digest.begin(), 32, derived.key.begin());
    std::copy_n(digest.begin() + 32, 32, derived.chain_code.begin());
    return derived;
}

bool is_valid_path(const std::string& path) {
    if (path.size() < 2 || path[0] != 'm') {
        return false;
    }

    std::size_t offset = 1;
    while (offset < path.size()) {
        if (path[offset] != '/') {
            return false;
        }
        ++offset;
        if (offset >= path.size()) {
            return false;
        }

        std::size_t start = offset;
        while (offset < path.size() && std::isdigit(static_cast<unsigned char>(path[offset])) != 0) {
            ++offset;
        }
        if (start == offset || offset >= path.size() || path[offset] != '\'') {
            return false;
        }
        ++offset;
    }

    return true;
}

} // namespace

Ed25519Bip32::Ed25519Bip32(const std::vector<std::uint8_t>& seed) {
    ensure_sodium();
    master_ = hmac_sha512(
        reinterpret_cast<const std::uint8_t*>(curve),
        std::char_traits<char>::length(curve),
        seed.data(),
        seed.size());
}

DerivedKey Ed25519Bip32::derive_path(const std::string& path) const {
    if (!is_valid_path(path)) {
        throw std::invalid_argument("invalid derivation path");
    }

    DerivedKey current = master_;
    std::stringstream stream(path.substr(2));
    std::string segment;
    while (std::getline(stream, segment, '/')) {
        segment.pop_back();
        const auto index = static_cast<std::uint32_t>(std::stoul(segment, nullptr, 10));
        const std::uint32_t hardened = index + hardened_offset;

        std::array<std::uint8_t, 1 + 32 + 4> buffer{};
        buffer[0] = 0;
        std::copy(current.key.begin(), current.key.end(), buffer.begin() + 1);
        buffer[33] = static_cast<std::uint8_t>((hardened >> 24U) & 0xFFU);
        buffer[34] = static_cast<std::uint8_t>((hardened >> 16U) & 0xFFU);
        buffer[35] = static_cast<std::uint8_t>((hardened >> 8U) & 0xFFU);
        buffer[36] = static_cast<std::uint8_t>(hardened & 0xFFU);

        current = hmac_sha512(current.chain_code.data(), current.chain_code.size(), buffer.data(), buffer.size());
    }

    return current;
}

} // namespace wallet
} // namespace solanatools