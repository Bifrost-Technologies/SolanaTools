#pragma once

#include <cstdint>
#include <vector>

namespace solanatools {
namespace core {

inline std::vector<std::uint8_t> shortvec_encode(std::size_t value) {
    std::vector<std::uint8_t> bytes;
    do {
        std::uint8_t current = static_cast<std::uint8_t>(value & 0x7FU);
        value >>= 7U;
        if (value != 0) {
            current |= 0x80U;
        }
        bytes.push_back(current);
    } while (value != 0);
    return bytes;
}

} // namespace core
} // namespace solanatools