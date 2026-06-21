#include "../include/solanatools/core/base58.hpp"

#include <array>
#include <stdexcept>

namespace solanatools {
namespace core {
namespace {

constexpr char alphabet[] = "123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz";

std::array<int, 128> build_reverse_lookup() {
    std::array<int, 128> lookup{};
    lookup.fill(-1);
    for (int index = 0; alphabet[index] != '\0'; ++index) {
        lookup[static_cast<std::size_t>(alphabet[index])] = index;
    }
    return lookup;
}

const std::array<int, 128> reverse_lookup = build_reverse_lookup();

} // namespace

bool is_base58(const std::string& value) {
    for (const unsigned char ch : value) {
        if (ch >= reverse_lookup.size() || reverse_lookup[ch] < 0) {
            return false;
        }
    }
    return true;
}

std::string base58_encode(const std::uint8_t* bytes, std::size_t size) {
    if (size == 0) {
        return {};
    }

    std::size_t zeroes = 0;
    while (zeroes < size && bytes[zeroes] == 0) {
        ++zeroes;
    }

    std::vector<std::uint8_t> encoded((size - zeroes) * 138 / 100 + 1);
    std::size_t encoded_length = 0;

    for (std::size_t index = zeroes; index < size; ++index) {
        int carry = bytes[index];
        std::size_t inner = 0;
        for (auto it = encoded.rbegin(); (carry != 0 || inner < encoded_length) && it != encoded.rend(); ++it, ++inner) {
            carry += 256 * (*it);
            *it = static_cast<std::uint8_t>(carry % 58);
            carry /= 58;
        }
        encoded_length = inner;
    }

    auto it = encoded.begin() + static_cast<std::ptrdiff_t>(encoded.size() - encoded_length);
    while (it != encoded.end() && *it == 0) {
        ++it;
    }

    std::string output(zeroes, '1');
    while (it != encoded.end()) {
        output.push_back(alphabet[*it]);
        ++it;
    }
    return output;
}

std::string base58_encode(const std::vector<std::uint8_t>& bytes) {
    return base58_encode(bytes.data(), bytes.size());
}

std::vector<std::uint8_t> base58_decode(const std::string& value) {
    if (value.empty()) {
        return {};
    }
    if (!is_base58(value)) {
        throw std::invalid_argument("input contains non-base58 characters");
    }

    std::size_t zeroes = 0;
    while (zeroes < value.size() && value[zeroes] == '1') {
        ++zeroes;
    }

    std::vector<std::uint8_t> decoded((value.size() - zeroes) * 733 / 1000 + 1);
    std::size_t length = 0;

    for (std::size_t index = zeroes; index < value.size(); ++index) {
        int carry = reverse_lookup[static_cast<std::size_t>(value[index])];
        std::size_t inner = 0;
        for (auto it = decoded.rbegin(); (carry != 0 || inner < length) && it != decoded.rend(); ++it, ++inner) {
            carry += 58 * (*it);
            *it = static_cast<std::uint8_t>(carry % 256);
            carry /= 256;
        }
        length = inner;
    }

    auto it = decoded.begin() + static_cast<std::ptrdiff_t>(decoded.size() - length);
    while (it != decoded.end() && *it == 0) {
        ++it;
    }

    std::vector<std::uint8_t> output(zeroes, 0);
    output.insert(output.end(), it, decoded.end());
    return output;
}

} // namespace core
} // namespace solanatools