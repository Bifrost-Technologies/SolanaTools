#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace solanatools {
namespace core {

inline std::string base64_encode(const std::vector<std::uint8_t>& bytes) {
    static constexpr char alphabet[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    std::string output;
    output.reserve(((bytes.size() + 2U) / 3U) * 4U);

    std::size_t index = 0;
    while (index + 3 <= bytes.size()) {
        const std::uint32_t chunk = (static_cast<std::uint32_t>(bytes[index]) << 16U) |
                                    (static_cast<std::uint32_t>(bytes[index + 1]) << 8U) |
                                    static_cast<std::uint32_t>(bytes[index + 2]);
        output.push_back(alphabet[(chunk >> 18U) & 0x3FU]);
        output.push_back(alphabet[(chunk >> 12U) & 0x3FU]);
        output.push_back(alphabet[(chunk >> 6U) & 0x3FU]);
        output.push_back(alphabet[chunk & 0x3FU]);
        index += 3;
    }

    const std::size_t remaining = bytes.size() - index;
    if (remaining == 1) {
        const std::uint32_t chunk = static_cast<std::uint32_t>(bytes[index]) << 16U;
        output.push_back(alphabet[(chunk >> 18U) & 0x3FU]);
        output.push_back(alphabet[(chunk >> 12U) & 0x3FU]);
        output.push_back('=');
        output.push_back('=');
    } else if (remaining == 2) {
        const std::uint32_t chunk = (static_cast<std::uint32_t>(bytes[index]) << 16U) |
                                    (static_cast<std::uint32_t>(bytes[index + 1]) << 8U);
        output.push_back(alphabet[(chunk >> 18U) & 0x3FU]);
        output.push_back(alphabet[(chunk >> 12U) & 0x3FU]);
        output.push_back(alphabet[(chunk >> 6U) & 0x3FU]);
        output.push_back('=');
    }

    return output;
}

} // namespace core
} // namespace solanatools