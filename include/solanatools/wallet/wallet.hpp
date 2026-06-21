#pragma once

#include <optional>
#include <string>
#include <vector>

#include "account.hpp"
#include "ed25519_bip32.hpp"
#include "mnemonic.hpp"
#include "seed_mode.hpp"
#include "word_list.hpp"

namespace solanatools {
namespace wallet {

class Wallet {
public:
    Wallet(WordCount word_count, std::string passphrase = "", SeedMode seed_mode = SeedMode::Ed25519Bip32);
    Wallet(WordCount word_count, WordList word_list, std::string passphrase = "", SeedMode seed_mode = SeedMode::Ed25519Bip32);
    explicit Wallet(Mnemonic mnemonic, std::string passphrase = "", SeedMode seed_mode = SeedMode::Ed25519Bip32);
    Wallet(const std::string& mnemonic_words, std::string passphrase = "", SeedMode seed_mode = SeedMode::Ed25519Bip32);
    Wallet(const std::string& mnemonic_words, WordList word_list, std::string passphrase = "", SeedMode seed_mode = SeedMode::Ed25519Bip32);
    explicit Wallet(std::vector<std::uint8_t> seed, std::string passphrase = "", SeedMode seed_mode = SeedMode::Ed25519Bip32);

    [[nodiscard]] const Account& account() const noexcept;
    [[nodiscard]] const std::optional<Mnemonic>& mnemonic() const noexcept;
    [[nodiscard]] Account get_account(int index) const;
    [[nodiscard]] std::vector<std::uint8_t> derive_mnemonic_seed() const;
    [[nodiscard]] std::vector<std::uint8_t> sign(const std::vector<std::uint8_t>& message, int account_index = 0) const;
    [[nodiscard]] bool verify(const std::vector<std::uint8_t>& message, const std::vector<std::uint8_t>& signature, int account_index = 0) const;

private:
    void initialize_first_account();

    static constexpr const char* derivation_path_template = "m/44'/501'/x'/0'";

    std::optional<Mnemonic> mnemonic_;
    std::string passphrase_;
    SeedMode seed_mode_{SeedMode::Ed25519Bip32};
    std::vector<std::uint8_t> seed_;
    std::optional<Ed25519Bip32> bip32_;
    Account account_{};
};

} // namespace wallet
} // namespace solanatools