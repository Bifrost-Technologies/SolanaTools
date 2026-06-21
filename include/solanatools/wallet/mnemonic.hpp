#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "word_count.hpp"
#include "word_list.hpp"

namespace solanatools {
namespace wallet {

class Mnemonic {
public:
    explicit Mnemonic(std::string sentence);
    Mnemonic(std::string sentence, WordList word_list);
    Mnemonic(WordList word_list, WordCount word_count);

    static Mnemonic generate(WordCount word_count = WordCount::TwentyFour, WordList word_list = WordList::English);

    [[nodiscard]] const std::string& sentence() const noexcept;
    [[nodiscard]] const std::vector<std::string>& words() const noexcept;
    [[nodiscard]] const std::vector<int>& indices() const noexcept;
    [[nodiscard]] bool is_valid_checksum() const noexcept;
    [[nodiscard]] std::vector<std::uint8_t> derive_seed(const std::string& passphrase = "") const;

private:
    Mnemonic(std::string sentence, std::vector<std::string> words, std::vector<int> indices, bool valid_checksum);

    std::string sentence_;
    std::vector<std::string> words_;
    std::vector<int> indices_;
    bool valid_checksum_{false};
};

} // namespace wallet
} // namespace solanatools