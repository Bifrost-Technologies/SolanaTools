#pragma once

#include <algorithm>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../core/base58.hpp"
#include "../core/bytes.hpp"
#include "../core/shortvec.hpp"
#include "message.hpp"
#include "../wallet/account.hpp"

namespace solanatools {
namespace transaction {

class TransactionBuilder {
public:
    TransactionBuilder& set_fee_payer(const solanatools::wallet::PublicKey& fee_payer) {
        message_builder_.set_fee_payer(fee_payer);
        return *this;
    }

    TransactionBuilder& set_recent_blockhash(std::string recent_blockhash) {
        message_builder_.set_recent_blockhash(std::move(recent_blockhash));
        return *this;
    }

    TransactionBuilder& add_instruction(TransactionInstruction instruction) {
        message_builder_.add_instruction(std::move(instruction));
        return *this;
    }

    [[nodiscard]] std::vector<std::uint8_t> compile_message() const {
        return message_builder_.build();
    }

    [[nodiscard]] std::vector<std::uint8_t> build(const std::vector<solanatools::wallet::Account>& signers) const {
        if (signers.empty()) {
            throw std::invalid_argument("at least one signer is required");
        }

        const auto message = message_builder_.build();
        const auto ordered_metas = message_builder_.ordered_account_metas();

        std::unordered_map<std::string, const solanatools::wallet::Account*> signers_by_key;
        signers_by_key.reserve(signers.size());
        for (const auto& signer : signers) {
            signers_by_key.emplace(signer.public_key().to_base58(), &signer);
        }

        std::vector<std::vector<std::uint8_t>> signatures;
        for (const auto& meta : ordered_metas) {
            if (!meta.is_signer) {
                continue;
            }
            const auto key = meta.public_key.to_base58();
            const auto signer = signers_by_key.find(key);
            if (signer == signers_by_key.end()) {
                throw std::runtime_error("missing signer for required account " + key);
            }
            signatures.push_back(signer->second->sign(message));
        }

        std::vector<std::uint8_t> output;
        solanatools::core::append_bytes(output, solanatools::core::shortvec_encode(signatures.size()));
        for (const auto& signature : signatures) {
            solanatools::core::append_bytes(output, signature);
        }
        solanatools::core::append_bytes(output, message);
        return output;
    }

    [[nodiscard]] std::vector<std::uint8_t> build(std::initializer_list<solanatools::wallet::Account> signers) const {
        return build(std::vector<solanatools::wallet::Account>(signers));
    }

private:
    MessageBuilder message_builder_;
};

} // namespace transaction
} // namespace solanatools