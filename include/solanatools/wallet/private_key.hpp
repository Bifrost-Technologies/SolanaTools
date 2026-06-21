#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace solanatools {
namespace wallet {

class PrivateKey {
public:
    static constexpr std::size_t length = 64;

    PrivateKey() = default;
    explicit PrivateKey(const std::array<std::uint8_t, length>& bytes);
    explicit PrivateKey(const std::vector<std::uint8_t>& bytes);
    explicit PrivateKey(const std::string& base58);

    [[nodiscard]] const std::array<std::uint8_t, length>& bytes() const noexcept;
    [[nodiscard]] std::string to_base58() const;
    [[nodiscard]] std::vector<std::uint8_t> sign(const std::vector<std::uint8_t>& message) const;

    [[nodiscard]] bool operator==(const PrivateKey& other) const noexcept;

private:
    std::array<std::uint8_t, length> bytes_{};
};

} // namespace wallet
} // namespace solanatools