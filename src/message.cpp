#include "../include/solanatools/transaction/message.hpp"

#include <algorithm>
#include <stdexcept>
#include <unordered_map>

#include "../include/solanatools/core/base58.hpp"
#include "../include/solanatools/core/bytes.hpp"
#include "../include/solanatools/core/shortvec.hpp"

namespace solanatools {
namespace transaction {

MessageBuilder& MessageBuilder::set_fee_payer(const solanatools::wallet::PublicKey& fee_payer) {
    fee_payer_ = fee_payer;
    return *this;
}

MessageBuilder& MessageBuilder::set_recent_blockhash(std::string recent_blockhash) {
    recent_blockhash_ = std::move(recent_blockhash);
    return *this;
}

MessageBuilder& MessageBuilder::add_instruction(TransactionInstruction instruction) {
    instructions_.push_back(std::move(instruction));
    return *this;
}

std::vector<AccountMeta> MessageBuilder::ordered_account_metas() const {
    if (!fee_payer_) {
        throw std::runtime_error("fee payer is required");
    }

    std::vector<AccountMeta> accounts;
    std::unordered_map<std::string, std::size_t> indices;

    auto add_or_merge = [&](const AccountMeta& meta) {
        const auto key = meta.public_key.to_base58();
        const auto existing = indices.find(key);
        if (existing == indices.end()) {
            indices.emplace(key, accounts.size());
            accounts.push_back(meta);
            return;
        }

        auto& current = accounts[existing->second];
        current.is_signer = current.is_signer || meta.is_signer;
        current.is_writable = current.is_writable || meta.is_writable;
    };

    for (const auto& instruction : instructions_) {
        for (const auto& key : instruction.keys) {
            add_or_merge(key);
        }
        add_or_merge(AccountMeta::read_only(instruction.program_id, false));
    }

    std::sort(accounts.begin(), accounts.end(), [](const AccountMeta& left, const AccountMeta& right) {
        if (left.is_signer != right.is_signer) {
            return left.is_signer && !right.is_signer;
        }
        if (left.is_writable != right.is_writable) {
            return left.is_writable && !right.is_writable;
        }
        return left.public_key.to_base58() < right.public_key.to_base58();
    });

    const auto fee_payer_base58 = fee_payer_->to_base58();
    accounts.erase(
        std::remove_if(accounts.begin(), accounts.end(), [&](const AccountMeta& meta) {
            return meta.public_key.to_base58() == fee_payer_base58;
        }),
        accounts.end());
    accounts.insert(accounts.begin(), AccountMeta::writable(*fee_payer_, true));

    return accounts;
}

MessageHeader MessageBuilder::build_header(const std::vector<AccountMeta>& ordered_metas) const {
    MessageHeader header;
    for (const auto& meta : ordered_metas) {
        if (meta.is_signer) {
            ++header.required_signatures;
            if (!meta.is_writable) {
                ++header.read_only_signed_accounts;
            }
        } else if (!meta.is_writable) {
            ++header.read_only_unsigned_accounts;
        }
    }
    return header;
}

std::vector<std::uint8_t> MessageBuilder::build() const {
    if (!recent_blockhash_) {
        throw std::runtime_error("recent blockhash is required");
    }
    if (instructions_.empty()) {
        throw std::runtime_error("at least one instruction is required");
    }

    const auto ordered_metas = ordered_account_metas();
    const auto header = build_header(ordered_metas);

    std::unordered_map<std::string, std::uint8_t> account_indices;
    for (std::size_t index = 0; index < ordered_metas.size(); ++index) {
        account_indices.emplace(ordered_metas[index].public_key.to_base58(), static_cast<std::uint8_t>(index));
    }

    std::vector<std::uint8_t> output;
    solanatools::core::append_u8(output, header.required_signatures);
    solanatools::core::append_u8(output, header.read_only_signed_accounts);
    solanatools::core::append_u8(output, header.read_only_unsigned_accounts);
    solanatools::core::append_bytes(output, solanatools::core::shortvec_encode(ordered_metas.size()));

    for (const auto& meta : ordered_metas) {
        solanatools::core::append_bytes(output, meta.public_key.bytes());
    }

    const auto recent_blockhash_bytes = solanatools::core::base58_decode(*recent_blockhash_);
    if (recent_blockhash_bytes.size() != solanatools::wallet::PublicKey::length) {
        throw std::runtime_error("recent blockhash must decode to 32 bytes");
    }
    solanatools::core::append_bytes(output, recent_blockhash_bytes);
    solanatools::core::append_bytes(output, solanatools::core::shortvec_encode(instructions_.size()));

    for (const auto& instruction : instructions_) {
        const auto program_key = instruction.program_id.to_base58();
        const auto program_index = account_indices.find(program_key);
        if (program_index == account_indices.end()) {
            throw std::runtime_error("program id missing from account list");
        }

        solanatools::core::append_u8(output, program_index->second);
        solanatools::core::append_bytes(output, solanatools::core::shortvec_encode(instruction.keys.size()));
        for (const auto& key : instruction.keys) {
            const auto account = account_indices.find(key.public_key.to_base58());
            if (account == account_indices.end()) {
                throw std::runtime_error("instruction account missing from account list");
            }
            solanatools::core::append_u8(output, account->second);
        }
        solanatools::core::append_bytes(output, solanatools::core::shortvec_encode(instruction.data.size()));
        solanatools::core::append_bytes(output, instruction.data);
    }

    return output;
}

} // namespace transaction
} // namespace solanatools