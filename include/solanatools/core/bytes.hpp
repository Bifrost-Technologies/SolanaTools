#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace solanatools {
namespace core {

inline void append_u8(std::vector<std::uint8_t>& output, std::uint8_t value) {
    output.push_back(value);
}

inline void append_u32_le(std::vector<std::uint8_t>& output, std::uint32_t value) {
    output.push_back(static_cast<std::uint8_t>(value & 0xFFU));
    output.push_back(static_cast<std::uint8_t>((value >> 8U) & 0xFFU));
    output.push_back(static_cast<std::uint8_t>((value >> 16U) & 0xFFU));
    output.push_back(static_cast<std::uint8_t>((value >> 24U) & 0xFFU));
}

inline void append_u64_le(std::vector<std::uint8_t>& output, std::uint64_t value) {
    for (int index = 0; index < 8; ++index) {
        output.push_back(static_cast<std::uint8_t>((value >> (index * 8)) & 0xFFU));
    }
}

inline void append_bytes(std::vector<std::uint8_t>& output, const std::vector<std::uint8_t>& bytes) {
    output.insert(output.end(), bytes.begin(), bytes.end());
}

template <std::size_t N>
inline void append_bytes(std::vector<std::uint8_t>& output, const std::array<std::uint8_t, N>& bytes) {
    output.insert(output.end(), bytes.begin(), bytes.end());
}

inline void append_bytes(std::vector<std::uint8_t>& output, const std::uint8_t* bytes, std::size_t length) {
    output.insert(output.end(), bytes, bytes + length);
}

inline std::uint32_t read_u32_le(const std::vector<std::uint8_t>& bytes, std::size_t offset = 0) {
    return static_cast<std::uint32_t>(bytes[offset]) |
           (static_cast<std::uint32_t>(bytes[offset + 1]) << 8U) |
           (static_cast<std::uint32_t>(bytes[offset + 2]) << 16U) |
           (static_cast<std::uint32_t>(bytes[offset + 3]) << 24U);
}

inline std::uint64_t read_u64_le(const std::vector<std::uint8_t>& bytes, std::size_t offset = 0) {
    std::uint64_t value = 0;
    for (int index = 0; index < 8; ++index) {
        value |= static_cast<std::uint64_t>(bytes[offset + static_cast<std::size_t>(index)]) << (index * 8);
    }
    return value;
}

} // namespace core
} // namespace solanatools