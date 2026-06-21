#include "../include/solanatools/wallet/wallet.hpp"

#include <stdexcept>

namespace solanatools {
namespace wallet {
namespace {

constexpr const char* derivation_path_template = "m/44'/501'/x'/0'";

std::string account_path(int index) {
    auto path = std::string{derivation_path_template};
    const auto marker = path.find('x');
    if (marker == std::string::npos) {
        throw std::runtime_error("invalid derivation path template");
    }
    path.replace(marker, 1, std::to_string(index));
    return path;
}

} // namespace

Wallet::Wallet(WordCount word_count, std::string passphrase, SeedMode seed_mode)
    : Wallet(Mnemonic::generate(word_count), std::move(passphrase), seed_mode) {
}

Wallet::Wallet(WordCount word_count, WordList word_list, std::string passphrase, SeedMode seed_mode)
    : Wallet(Mnemonic::generate(word_count, word_list), std::move(passphrase), seed_mode) {
}

Wallet::Wallet(Mnemonic mnemonic, std::string passphrase, SeedMode seed_mode)
    : mnemonic_(std::move(mnemonic)),
      passphrase_(std::move(passphrase)),
      seed_mode_(seed_mode) {
    seed_ = derive_mnemonic_seed();
    initialize_first_account();
}

Wallet::Wallet(const std::string& mnemonic_words, std::string passphrase, SeedMode seed_mode)
    : Wallet(Mnemonic{mnemonic_words}, std::move(passphrase), seed_mode) {
}

Wallet::Wallet(const std::string& mnemonic_words, WordList word_list, std::string passphrase, SeedMode seed_mode)
    : Wallet(Mnemonic{mnemonic_words, word_list}, std::move(passphrase), seed_mode) {
}

Wallet::Wallet(std::vector<std::uint8_t> seed, std::string passphrase, SeedMode seed_mode)
    : passphrase_(std::move(passphrase)),
      seed_mode_(seed_mode),
      seed_(std::move(seed)) {
    if (seed_.size() != 64U) {
        throw std::invalid_argument("seed must be 64 bytes");
    }
    initialize_first_account();
}

const Account& Wallet::account() const noexcept {
    return account_;
}

const std::optional<Mnemonic>& Wallet::mnemonic() const noexcept {
    return mnemonic_;
}

Account Wallet::get_account(int index) const {
    if (index < 0) {
        throw std::invalid_argument("account index must be non-negative");
    }
    if (seed_mode_ != SeedMode::Ed25519Bip32) {
        throw std::runtime_error("seed mode does not support deriving multiple Ed25519 BIP32 accounts");
    }
    if (!bip32_) {
        throw std::runtime_error("wallet is missing bip32 derivation state");
    }

    const auto derived = bip32_->derive_path(account_path(index));
    return Account::from_seed(derived.key);
}

std::vector<std::uint8_t> Wallet::derive_mnemonic_seed() const {
    if (!seed_.empty()) {
        return seed_;
    }
    if (!mnemonic_) {
        throw std::runtime_error("wallet has no mnemonic to derive from");
    }
    if (seed_mode_ == SeedMode::Bip39) {
        return mnemonic_->derive_seed(passphrase_);
    }
    return mnemonic_->derive_seed();
}

std::vector<std::uint8_t> Wallet::sign(const std::vector<std::uint8_t>& message, int account_index) const {
    return get_account(account_index).sign(message);
}

bool Wallet::verify(const std::vector<std::uint8_t>& message, const std::vector<std::uint8_t>& signature, int account_index) const {
    return get_account(account_index).verify(message, signature);
}

void Wallet::initialize_first_account() {
    if (seed_mode_ == SeedMode::Ed25519Bip32) {
        bip32_.emplace(seed_);
        account_ = get_account(0);
        return;
    }

    std::array<std::uint8_t, Account::public_key_length> seed_prefix{};
    std::copy_n(seed_.begin(), seed_prefix.size(), seed_prefix.begin());
    account_ = Account::from_seed(seed_prefix);
}

} // namespace wallet
} // namespace solanatools