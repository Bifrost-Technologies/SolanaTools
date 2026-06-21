#include "../include/solanatools/wallet/public_key.hpp"
#include "../include/solanatools/core/bytes.hpp"

#include <algorithm>
#include <limits>
#include <optional>

#include <sodium.h>

namespace solanatools {
namespace wallet {
namespace {

constexpr const char* program_derived_address_string = "ProgramDerivedAddress";

void ensure_sodium() {
    static const int initialized = sodium_init();
    if (initialized < 0) {
        throw std::runtime_error("failed to initialize libsodium");
    }
}

bool is_on_curve_impl(const std::array<std::uint8_t, PublicKey::length>& bytes) {
    ensure_sodium();
    return crypto_core_ed25519_is_valid_point(bytes.data()) == 1;
}

} // namespace

bool PublicKey::is_on_curve() const {
    return is_on_curve_impl(bytes_);
}

bool PublicKey::is_valid(const std::string& base58, bool validate_curve) {
    if (!solanatools::core::is_base58(base58)) {
        return false;
    }
    try {
        return PublicKey(base58).is_valid(validate_curve);
    } catch (...) {
        return false;
    }
}

bool PublicKey::is_valid(const std::vector<std::uint8_t>& bytes, bool validate_curve) {
    if (bytes.size() != length) {
        return false;
    }
    try {
        return PublicKey(bytes).is_valid(validate_curve);
    } catch (...) {
        return false;
    }
}

std::optional<PublicKey> PublicKey::try_create_program_address(
    const std::vector<std::vector<std::uint8_t>>& seeds,
    const PublicKey& program_id) {
    ensure_sodium();

    std::vector<std::uint8_t> buffer;
    buffer.reserve((seeds.size() + 2U) * length);
    for (const auto& seed : seeds) {
        if (seed.size() > length) {
            throw std::invalid_argument("max seed length exceeded");
        }
        buffer.insert(buffer.end(), seed.begin(), seed.end());
    }
    const auto& program_bytes = program_id.bytes();
    buffer.insert(buffer.end(), program_bytes.begin(), program_bytes.end());
    buffer.insert(
        buffer.end(),
        program_derived_address_string,
        program_derived_address_string + std::char_traits<char>::length(program_derived_address_string));

    std::array<std::uint8_t, crypto_hash_sha256_BYTES> hash{};
    crypto_hash_sha256(hash.data(), buffer.data(), static_cast<unsigned long long>(buffer.size()));

    std::array<std::uint8_t, length> key_bytes{};
    std::copy_n(hash.begin(), key_bytes.size(), key_bytes.begin());
    PublicKey derived(key_bytes);
    if (derived.is_on_curve()) {
        return std::nullopt;
    }
    return derived;
}

bool PublicKey::try_find_program_address(
    const std::vector<std::vector<std::uint8_t>>& seeds,
    const PublicKey& program_id,
    PublicKey& address,
    std::uint8_t& bump_seed) {
    auto buffer = seeds;
    buffer.emplace_back(1, 0);

    for (int bump = std::numeric_limits<std::uint8_t>::max(); bump > 0; --bump) {
        buffer.back()[0] = static_cast<std::uint8_t>(bump);
        const auto derived = try_create_program_address(buffer, program_id);
        if (derived.has_value()) {
            address = *derived;
            bump_seed = static_cast<std::uint8_t>(bump);
            return true;
        }
    }

    bump_seed = 0;
    return false;
}

bool PublicKey::try_create_with_seed(
    const PublicKey& from_public_key,
    const std::string& seed,
    const PublicKey& program_id,
    PublicKey& public_key_out) {
    ensure_sodium();

    std::vector<std::uint8_t> buffer;
    buffer.reserve(PublicKey::length * 2U + seed.size());
    solanatools::core::append_bytes(buffer, from_public_key.bytes());
    buffer.insert(buffer.end(), seed.begin(), seed.end());
    solanatools::core::append_bytes(buffer, program_id.bytes());

    const auto suffix_length = std::char_traits<char>::length(program_derived_address_string);
    if (buffer.size() >= suffix_length &&
        std::equal(
            buffer.end() - static_cast<std::ptrdiff_t>(suffix_length),
            buffer.end(),
            program_derived_address_string)) {
        return false;
    }

    std::array<std::uint8_t, crypto_hash_sha256_BYTES> hash{};
    crypto_hash_sha256(hash.data(), buffer.data(), static_cast<unsigned long long>(buffer.size()));

    std::array<std::uint8_t, length> key_bytes{};
    std::copy_n(hash.begin(), key_bytes.size(), key_bytes.begin());
    public_key_out = PublicKey(key_bytes);
    return true;
}

} // namespace wallet
} // namespace solanatools