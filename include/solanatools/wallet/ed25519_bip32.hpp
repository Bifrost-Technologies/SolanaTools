#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace solanatools {
namespace wallet {

struct DerivedKey {
    std::array<std::uint8_t, 32> key{};
    std::array<std::uint8_t, 32> chain_code{};
};

class Ed25519Bip32 {
public:
    explicit Ed25519Bip32(const std::vector<std::uint8_t>& seed);

    [[nodiscard]] DerivedKey derive_path(const std::string& path) const;

private:
    DerivedKey master_{};
};

} // namespace wallet
} // namespace solanatools