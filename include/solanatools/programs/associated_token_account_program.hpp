#pragma once

#include <stdexcept>

#include "decoded_instruction.hpp"
#include "system_program.hpp"
#include "token_program.hpp"

namespace solanatools {
namespace programs {

class AssociatedTokenAccountProgram {
public:
    static solanatools::wallet::PublicKey program_id() {
        return solanatools::wallet::PublicKey("ATokenGPvbdGVxr1b2hvZbsiqW5xWH25efTNsLJA8knL");
    }

    static solanatools::wallet::PublicKey derive_associated_token_account(
        const solanatools::wallet::PublicKey& owner,
        const solanatools::wallet::PublicKey& mint) {
        solanatools::wallet::PublicKey address;
        std::uint8_t bump_seed = 0;
        const bool success = solanatools::wallet::PublicKey::try_find_program_address(
            {
                std::vector<std::uint8_t>(owner.bytes().begin(), owner.bytes().end()),
                std::vector<std::uint8_t>(TokenProgram::program_id().bytes().begin(), TokenProgram::program_id().bytes().end()),
                std::vector<std::uint8_t>(mint.bytes().begin(), mint.bytes().end())
            },
            program_id(),
            address,
            bump_seed);
        if (!success) {
            throw std::runtime_error("failed to derive associated token account");
        }
        return address;
    }

    static solanatools::transaction::TransactionInstruction create_associated_token_account(
        const solanatools::wallet::PublicKey& payer,
        const solanatools::wallet::PublicKey& owner,
        const solanatools::wallet::PublicKey& mint) {
        const auto associated_token_address = derive_associated_token_account(owner, mint);
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(payer, true),
                solanatools::transaction::AccountMeta::writable(associated_token_address, false),
                solanatools::transaction::AccountMeta::read_only(owner, false),
                solanatools::transaction::AccountMeta::read_only(mint, false),
                solanatools::transaction::AccountMeta::read_only(SystemProgram::program_id(), false),
                solanatools::transaction::AccountMeta::read_only(TokenProgram::program_id(), false),
                solanatools::transaction::AccountMeta::read_only(solanatools::wallet::PublicKey("SysvarRent111111111111111111111111111111111"), false)
            },
            {}
        };
    }

    static DecodedInstruction decode(
        const std::vector<std::uint8_t>&,
        const std::vector<solanatools::wallet::PublicKey>& keys,
        const std::vector<std::uint8_t>& key_indices) {
        DecodedInstruction decoded{program_id(), "Associated Token Account Program", "Create Associated Token Account", {}, {}};
        if (key_indices.size() > 0U) {
            decoded.values.emplace("Payer", keys[key_indices[0]].to_base58());
        }
        if (key_indices.size() > 1U) {
            decoded.values.emplace("Associated Token Account", keys[key_indices[1]].to_base58());
        }
        if (key_indices.size() > 2U) {
            decoded.values.emplace("Owner", keys[key_indices[2]].to_base58());
        }
        if (key_indices.size() > 3U) {
            decoded.values.emplace("Mint", keys[key_indices[3]].to_base58());
        }
        return decoded;
    }
};

} // namespace programs
} // namespace solanatools