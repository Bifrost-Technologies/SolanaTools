#pragma once

#include <cstdint>

namespace solanatools {
namespace core {

class Sol final {
public:
    static constexpr std::uint64_t lamports_per_sol = 1000000000ULL;

    [[nodiscard]] static constexpr double from_lamports(std::uint64_t lamports) noexcept {
        return static_cast<double>(lamports) / static_cast<double>(lamports_per_sol);
    }

    [[nodiscard]] static constexpr std::uint64_t to_lamports(double sol) noexcept {
        return static_cast<std::uint64_t>(sol * static_cast<double>(lamports_per_sol));
    }
};

} // namespace core
} // namespace solanatools