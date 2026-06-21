#include "../include/solanatools/wallet/private_key.hpp"

#include <algorithm>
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

PrivateKey::PrivateKey(const std::array<std::uint8_t, length>& bytes)
    : bytes_(bytes) {
}

PrivateKey::PrivateKey(const std::vector<std::uint8_t>& bytes) {
    if (bytes.size() != length) {
        throw std::invalid_argument("private key must be 64 bytes");
    }
    std::copy(bytes.begin(), bytes.end(), bytes_.begin());
}

PrivateKey::PrivateKey(const std::string& base58) {
    const auto decoded = solanatools::core::base58_decode(base58);
    if (decoded.size() != length) {
        throw std::invalid_argument("private key must decode to 64 bytes");
    }
    std::copy(decoded.begin(), decoded.end(), bytes_.begin());
}

const std::array<std::uint8_t, PrivateKey::length>& PrivateKey::bytes() const noexcept {
    return bytes_;
}

std::string PrivateKey::to_base58() const {
    return solanatools::core::base58_encode(bytes_.data(), bytes_.size());
}

std::vector<std::uint8_t> PrivateKey::sign(const std::vector<std::uint8_t>& message) const {
    ensure_sodium();
    std::vector<std::uint8_t> signature(crypto_sign_BYTES);
    unsigned long long signature_size = 0;
    crypto_sign_detached(signature.data(), &signature_size, message.data(), message.size(), bytes_.data());
    signature.resize(static_cast<std::size_t>(signature_size));
    return signature;
}

bool PrivateKey::operator==(const PrivateKey& other) const noexcept {
    return bytes_ == other.bytes_;
}

} // namespace wallet
} // namespace solanatools