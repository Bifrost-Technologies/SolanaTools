#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "../core/base58.hpp"

namespace solanatools {
namespace wallet {

class PublicKey {
public:
    static constexpr std::size_t length = 32;

    PublicKey() = default;

    explicit PublicKey(const std::vector<std::uint8_t>& bytes) {
        if (bytes.size() != length) {
            throw std::invalid_argument("public key must be 32 bytes");
        }
        std::copy(bytes.begin(), bytes.end(), bytes_.begin());
    }

    explicit PublicKey(const std::array<std::uint8_t, length>& bytes)
        : bytes_(bytes) {
    }

    explicit PublicKey(const std::string& base58) {
        const auto decoded = solanatools::core::base58_decode(base58);
        if (decoded.size() != length) {
            throw std::invalid_argument("public key must decode to 32 bytes");
        }
        std::copy(decoded.begin(), decoded.end(), bytes_.begin());
    }

    [[nodiscard]] const std::array<std::uint8_t, length>& bytes() const noexcept {
        return bytes_;
    }

    [[nodiscard]] std::string to_base58() const {
        return solanatools::core::base58_encode(bytes_.data(), bytes_.size());
    }

    [[nodiscard]] bool is_on_curve() const;

    [[nodiscard]] bool is_valid(bool validate_curve = false) const noexcept {
        return !validate_curve || is_on_curve();
    }

    static bool is_valid(const std::string& base58, bool validate_curve = false);
    static bool is_valid(const std::vector<std::uint8_t>& bytes, bool validate_curve = false);

    static std::optional<PublicKey> try_create_program_address(
        const std::vector<std::vector<std::uint8_t>>& seeds,
        const PublicKey& program_id);

    static bool try_find_program_address(
        const std::vector<std::vector<std::uint8_t>>& seeds,
        const PublicKey& program_id,
        PublicKey& address,
        std::uint8_t& bump_seed);

    static bool try_create_with_seed(
        const PublicKey& from_public_key,
        const std::string& seed,
        const PublicKey& program_id,
        PublicKey& public_key_out);

    [[nodiscard]] bool operator==(const PublicKey& other) const noexcept {
        return bytes_ == other.bytes_;
    }

    [[nodiscard]] bool operator<(const PublicKey& other) const noexcept {
        return to_base58() < other.to_base58();
    }

private:
    std::array<std::uint8_t, length> bytes_{};
};

} // namespace wallet
} // namespace solanatools