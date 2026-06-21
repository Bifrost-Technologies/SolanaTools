#include "../include/solanatools/wallet/mnemonic.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

#include <sodium.h>

#include "bip39_english_words.hpp"

namespace solanatools {
namespace wallet {
namespace {

void validate_word_list(WordList word_list) {
    if (word_list != WordList::English) {
        throw std::invalid_argument("unsupported word list");
    }
}

constexpr int entropy_bits_by_word_count[] = {128, 160, 192, 224, 256};
constexpr int checksum_bits_by_word_count[] = {4, 5, 6, 7, 8};
constexpr int word_counts[] = {12, 15, 18, 21, 24};

void ensure_sodium() {
    static const int initialized = sodium_init();
    if (initialized < 0) {
        throw std::runtime_error("failed to initialize libsodium");
    }
}

const std::unordered_map<std::string, int>& english_word_lookup() {
    static const std::unordered_map<std::string, int> lookup = [] {
        std::unordered_map<std::string, int> map;
        map.reserve(bip39::english_words.size());
        for (std::size_t index = 0; index < bip39::english_words.size(); ++index) {
            map.emplace(std::string{bip39::english_words[index]}, static_cast<int>(index));
        }
        return map;
    }();
    return lookup;
}

int word_count_index(int word_count) {
    for (int index = 0; index < 5; ++index) {
        if (word_counts[index] == word_count) {
            return index;
        }
    }
    return -1;
}

std::vector<std::string> split_words(const std::string& sentence) {
    std::vector<std::string> words;
    std::string current;
    for (std::size_t index = 0; index < sentence.size();) {
        const unsigned char ch = static_cast<unsigned char>(sentence[index]);
        const bool is_ascii_space = ch < 0x80U && std::isspace(ch) != 0;
        const bool is_ideographic_space =
            index + 2U < sentence.size() &&
            static_cast<unsigned char>(sentence[index]) == 0xE3U &&
            static_cast<unsigned char>(sentence[index + 1U]) == 0x80U &&
            static_cast<unsigned char>(sentence[index + 2U]) == 0x80U;
        if (is_ascii_space || is_ideographic_space) {
            if (!current.empty()) {
                words.push_back(current);
                current.clear();
            }
            index += is_ideographic_space ? 3U : 1U;
            continue;
        }

        current.push_back(sentence[index]);
        ++index;
    }
    if (!current.empty()) {
        words.push_back(current);
    }
    return words;
}

std::string join_words(const std::vector<std::string>& words) {
    std::ostringstream stream;
    for (std::size_t index = 0; index < words.size(); ++index) {
        if (index != 0) {
            stream << ' ';
        }
        stream << words[index];
    }
    return stream.str();
}

std::array<std::uint8_t, crypto_hash_sha256_BYTES> sha256(const std::vector<std::uint8_t>& data) {
    std::array<std::uint8_t, crypto_hash_sha256_BYTES> hash{};
    crypto_hash_sha256(hash.data(), data.data(), static_cast<unsigned long long>(data.size()));
    return hash;
}

std::vector<bool> bytes_to_bits_msb(const std::vector<std::uint8_t>& bytes, int bit_count = -1) {
    const int max_bits = static_cast<int>(bytes.size() * 8U);
    const int limit = bit_count < 0 ? max_bits : bit_count;
    std::vector<bool> bits;
    bits.reserve(static_cast<std::size_t>(limit));
    for (int bit_index = 0; bit_index < limit; ++bit_index) {
        const std::size_t byte_index = static_cast<std::size_t>(bit_index / 8);
        const int bit_in_byte = 7 - (bit_index % 8);
        bits.push_back(((bytes[byte_index] >> bit_in_byte) & 1U) != 0U);
    }
    return bits;
}

std::vector<std::uint8_t> bits_to_bytes_msb(const std::vector<bool>& bits, int bit_count) {
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>((bit_count + 7) / 8), 0);
    for (int bit_index = 0; bit_index < bit_count; ++bit_index) {
        if (!bits[static_cast<std::size_t>(bit_index)]) {
            continue;
        }
        const std::size_t byte_index = static_cast<std::size_t>(bit_index / 8);
        const int bit_in_byte = 7 - (bit_index % 8);
        bytes[byte_index] |= static_cast<std::uint8_t>(1U << bit_in_byte);
    }
    return bytes;
}

std::vector<int> bits_to_indices(const std::vector<bool>& bits) {
    if (bits.size() % 11U != 0U) {
        throw std::invalid_argument("bit count must be divisible by 11");
    }
    std::vector<int> indices;
    indices.reserve(bits.size() / 11U);
    for (std::size_t offset = 0; offset < bits.size(); offset += 11U) {
        int value = 0;
        for (std::size_t bit = 0; bit < 11U; ++bit) {
            value = (value << 1) | (bits[offset + bit] ? 1 : 0);
        }
        indices.push_back(value);
    }
    return indices;
}

std::vector<bool> indices_to_bits(const std::vector<int>& indices) {
    std::vector<bool> bits;
    bits.reserve(indices.size() * 11U);
    for (const int value : indices) {
        if (value < 0 || value >= 2048) {
            throw std::invalid_argument("mnemonic index out of range");
        }
        for (int shift = 10; shift >= 0; --shift) {
            bits.push_back(((value >> shift) & 1) != 0);
        }
    }
    return bits;
}

std::vector<std::uint8_t> hmac_sha512(const std::vector<std::uint8_t>& key, const std::vector<std::uint8_t>& data) {
    crypto_auth_hmacsha512_state state;
    std::vector<std::uint8_t> digest(crypto_auth_hmacsha512_BYTES);
    crypto_auth_hmacsha512_init(&state, key.data(), key.size());
    crypto_auth_hmacsha512_update(&state, data.data(), static_cast<unsigned long long>(data.size()));
    crypto_auth_hmacsha512_final(&state, digest.data());
    return digest;
}

std::vector<std::uint8_t> pbkdf2_hmac_sha512(
    const std::vector<std::uint8_t>& password,
    const std::vector<std::uint8_t>& salt,
    std::uint32_t iterations,
    std::size_t length) {
    const std::size_t block_length = crypto_auth_hmacsha512_BYTES;
    const std::size_t blocks = (length + block_length - 1U) / block_length;
    std::vector<std::uint8_t> output;
    output.reserve(blocks * block_length);

    for (std::uint32_t block = 1; block <= blocks; ++block) {
        std::vector<std::uint8_t> salt_block = salt;
        salt_block.push_back(static_cast<std::uint8_t>((block >> 24U) & 0xFFU));
        salt_block.push_back(static_cast<std::uint8_t>((block >> 16U) & 0xFFU));
        salt_block.push_back(static_cast<std::uint8_t>((block >> 8U) & 0xFFU));
        salt_block.push_back(static_cast<std::uint8_t>(block & 0xFFU));

        std::vector<std::uint8_t> u = hmac_sha512(password, salt_block);
        std::vector<std::uint8_t> t = u;
        for (std::uint32_t round = 1; round < iterations; ++round) {
            u = hmac_sha512(password, u);
            for (std::size_t index = 0; index < block_length; ++index) {
                t[index] ^= u[index];
            }
        }

        output.insert(output.end(), t.begin(), t.end());
    }

    output.resize(length);
    return output;
}

bool validate_checksum(const std::vector<int>& indices) {
    const int count_index = word_count_index(static_cast<int>(indices.size()));
    if (count_index < 0) {
        return false;
    }

    const int checksum_bits = checksum_bits_by_word_count[count_index];
    const int entropy_bits = entropy_bits_by_word_count[count_index];
    const auto bits = indices_to_bits(indices);
    const auto entropy = bits_to_bytes_msb(bits, entropy_bits);
    const auto hash = sha256(entropy);
    const auto checksum = bytes_to_bits_msb(std::vector<std::uint8_t>(hash.begin(), hash.end()), checksum_bits);

    for (int bit = 0; bit < checksum_bits; ++bit) {
        if (bits[static_cast<std::size_t>(entropy_bits + bit)] != checksum[static_cast<std::size_t>(bit)]) {
            return false;
        }
    }
    return true;
}

std::vector<int> parse_indices(const std::vector<std::string>& words, WordList word_list) {
    validate_word_list(word_list);
    const auto& lookup = english_word_lookup();
    std::vector<int> indices;
    indices.reserve(words.size());
    for (const auto& word : words) {
        const auto found = lookup.find(word);
        if (found == lookup.end()) {
            throw std::invalid_argument("word is not in the BIP39 English word list: " + word);
        }
        indices.push_back(found->second);
    }
    return indices;
}

} // namespace

Mnemonic::Mnemonic(std::string sentence)
    : Mnemonic(std::move(sentence), WordList::English) {}

Mnemonic::Mnemonic(std::string sentence, WordList word_list)
    : Mnemonic("", {}, {}, false) {
    const auto words = split_words(sentence);
    if (word_count_index(static_cast<int>(words.size())) < 0) {
        throw std::invalid_argument("word count should be 12, 15, 18, 21, or 24");
    }

    sentence_ = join_words(words);
    words_ = words;
    indices_ = parse_indices(words_, word_list);
    valid_checksum_ = validate_checksum(indices_);
}

Mnemonic::Mnemonic(WordList word_list, WordCount word_count)
    : Mnemonic(generate(word_count, word_list)) {}

Mnemonic::Mnemonic(std::string sentence, std::vector<std::string> words, std::vector<int> indices, bool valid_checksum)
    : sentence_(std::move(sentence)),
      words_(std::move(words)),
      indices_(std::move(indices)),
      valid_checksum_(valid_checksum) {
}

Mnemonic Mnemonic::generate(WordCount word_count, WordList word_list) {
    ensure_sodium();
    validate_word_list(word_list);
    const int count_index = word_count_index(static_cast<int>(word_count));
    if (count_index < 0) {
        throw std::invalid_argument("unsupported word count");
    }

    const int entropy_bits = entropy_bits_by_word_count[count_index];
    const int checksum_bits = checksum_bits_by_word_count[count_index];

    std::vector<std::uint8_t> entropy(static_cast<std::size_t>(entropy_bits / 8), 0);
    randombytes_buf(entropy.data(), entropy.size());

    auto bits = bytes_to_bits_msb(entropy);
    const auto hash = sha256(entropy);
    const auto checksum = bytes_to_bits_msb(std::vector<std::uint8_t>(hash.begin(), hash.end()), checksum_bits);
    bits.insert(bits.end(), checksum.begin(), checksum.end());

    const auto indices = bits_to_indices(bits);
    std::vector<std::string> words;
    words.reserve(indices.size());
    for (const int index : indices) {
        words.emplace_back(bip39::english_words[static_cast<std::size_t>(index)]);
    }

    return Mnemonic(join_words(words), std::move(words), indices, true);
}

const std::string& Mnemonic::sentence() const noexcept {
    return sentence_;
}

const std::vector<std::string>& Mnemonic::words() const noexcept {
    return words_;
}

const std::vector<int>& Mnemonic::indices() const noexcept {
    return indices_;
}

bool Mnemonic::is_valid_checksum() const noexcept {
    return valid_checksum_;
}

std::vector<std::uint8_t> Mnemonic::derive_seed(const std::string& passphrase) const {
    ensure_sodium();
    const std::vector<std::uint8_t> password(sentence_.begin(), sentence_.end());
    std::vector<std::uint8_t> salt{'m', 'n', 'e', 'm', 'o', 'n', 'i', 'c'};
    salt.insert(salt.end(), passphrase.begin(), passphrase.end());
    return pbkdf2_hmac_sha512(password, salt, 2048, 64);
}

} // namespace wallet
} // namespace solanatools