#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace solanatools {
namespace core {

std::string base58_encode(const std::uint8_t* bytes, std::size_t length);
std::string base58_encode(const std::vector<std::uint8_t>& bytes);
std::vector<std::uint8_t> base58_decode(const std::string& value);
bool is_base58(const std::string& value);

} // namespace core
} // namespace solanatools