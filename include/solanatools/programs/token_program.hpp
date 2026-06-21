#pragma once

#include <optional>

#include "decoded_instruction.hpp"
#include "authority_type.hpp"
#include "../core/bytes.hpp"
#include "../transaction/instruction.hpp"

namespace solanatools {
namespace programs {

class TokenProgram {
public:
    static constexpr std::size_t mint_account_data_size = 82;
    static constexpr std::size_t token_account_data_size = 165;
    static constexpr std::size_t multisig_account_data_size = 355;

    static solanatools::wallet::PublicKey program_id() {
        return solanatools::wallet::PublicKey("TokenkegQfeZyiNwAJbNbGKPFXCWuBvf9Ss623VQ5DA");
    }

    static solanatools::wallet::PublicKey rent_sysvar_id() {
        return solanatools::wallet::PublicKey("SysvarRent111111111111111111111111111111111");
    }

    static solanatools::transaction::TransactionInstruction initialize_account(
        const solanatools::wallet::PublicKey& account,
        const solanatools::wallet::PublicKey& mint,
        const solanatools::wallet::PublicKey& authority) {
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(account, false),
                solanatools::transaction::AccountMeta::read_only(mint, false),
                solanatools::transaction::AccountMeta::read_only(authority, false),
                solanatools::transaction::AccountMeta::read_only(rent_sysvar_id(), false)
            },
            {1}
        };
    }

    static solanatools::transaction::TransactionInstruction initialize_multi_signature(
        const solanatools::wallet::PublicKey& multi_signature,
        const std::vector<solanatools::wallet::PublicKey>& signers,
        std::uint8_t required_signers) {
        std::vector<std::uint8_t> data;
        solanatools::core::append_u8(data, 2);
        solanatools::core::append_u8(data, required_signers);

        std::vector<solanatools::transaction::AccountMeta> keys{
            solanatools::transaction::AccountMeta::writable(multi_signature, false),
            solanatools::transaction::AccountMeta::read_only(rent_sysvar_id(), false)
        };
        for (const auto& signer : signers) {
            keys.push_back(solanatools::transaction::AccountMeta::read_only(signer, false));
        }

        return solanatools::transaction::TransactionInstruction{program_id(), std::move(keys), std::move(data)};
    }

    static solanatools::transaction::TransactionInstruction initialize_mint(
        const solanatools::wallet::PublicKey& mint,
        std::uint8_t decimals,
        const solanatools::wallet::PublicKey& mint_authority,
        std::optional<solanatools::wallet::PublicKey> freeze_authority = std::nullopt) {
        std::vector<std::uint8_t> data;
        data.reserve(67);
        solanatools::core::append_u8(data, 0);
        solanatools::core::append_u8(data, decimals);
        solanatools::core::append_bytes(data, mint_authority.bytes());
        solanatools::core::append_u8(data, freeze_authority.has_value() ? 1U : 0U);
        const auto authority = freeze_authority.value_or(solanatools::wallet::PublicKey{});
        solanatools::core::append_bytes(data, authority.bytes());

        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(mint, false),
                solanatools::transaction::AccountMeta::read_only(rent_sysvar_id(), false)
            },
            std::move(data)
        };
    }

    static solanatools::transaction::TransactionInstruction transfer(
        const solanatools::wallet::PublicKey& source,
        const solanatools::wallet::PublicKey& destination,
        std::uint64_t amount,
        const solanatools::wallet::PublicKey& authority,
        std::vector<solanatools::wallet::PublicKey> signers = {}) {
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            add_signers({
                solanatools::transaction::AccountMeta::writable(source, false),
                solanatools::transaction::AccountMeta::writable(destination, false)
            }, authority, signers),
            encode_amount_instruction(3, amount)
        };
    }

    static solanatools::transaction::TransactionInstruction transfer_checked(
        const solanatools::wallet::PublicKey& source,
        const solanatools::wallet::PublicKey& destination,
        std::uint64_t amount,
        std::uint8_t decimals,
        const solanatools::wallet::PublicKey& authority,
        const solanatools::wallet::PublicKey& token_mint,
        std::vector<solanatools::wallet::PublicKey> signers = {}) {
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            add_signers({
                solanatools::transaction::AccountMeta::writable(source, false),
                solanatools::transaction::AccountMeta::read_only(token_mint, false),
                solanatools::transaction::AccountMeta::writable(destination, false)
            }, authority, signers),
            encode_amount_checked_instruction(12, amount, decimals)
        };
    }

    static solanatools::transaction::TransactionInstruction mint_to(
        const solanatools::wallet::PublicKey& mint,
        const solanatools::wallet::PublicKey& destination,
        std::uint64_t amount,
        const solanatools::wallet::PublicKey& mint_authority,
        std::vector<solanatools::wallet::PublicKey> signers = {}) {
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            add_signers({
                solanatools::transaction::AccountMeta::writable(mint, false),
                solanatools::transaction::AccountMeta::writable(destination, false)
            }, mint_authority, signers),
            encode_amount_instruction(7, amount)
        };
    }

    static solanatools::transaction::TransactionInstruction mint_to_checked(
        const solanatools::wallet::PublicKey& mint,
        const solanatools::wallet::PublicKey& destination,
        const solanatools::wallet::PublicKey& mint_authority,
        std::uint64_t amount,
        std::uint8_t decimals,
        std::vector<solanatools::wallet::PublicKey> signers = {}) {
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            add_signers({
                solanatools::transaction::AccountMeta::writable(mint, false),
                solanatools::transaction::AccountMeta::writable(destination, false)
            }, mint_authority, signers),
            encode_amount_checked_instruction(14, amount, decimals)
        };
    }

    static solanatools::transaction::TransactionInstruction approve(
        const solanatools::wallet::PublicKey& source,
        const solanatools::wallet::PublicKey& delegate_public_key,
        const solanatools::wallet::PublicKey& authority,
        std::uint64_t amount,
        std::vector<solanatools::wallet::PublicKey> signers = {}) {
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            add_signers({
                solanatools::transaction::AccountMeta::writable(source, false),
                solanatools::transaction::AccountMeta::read_only(delegate_public_key, false)
            }, authority, signers),
            encode_amount_instruction(4, amount)
        };
    }

    static solanatools::transaction::TransactionInstruction approve_checked(
        const solanatools::wallet::PublicKey& source,
        const solanatools::wallet::PublicKey& delegate_public_key,
        std::uint64_t amount,
        std::uint8_t decimals,
        const solanatools::wallet::PublicKey& authority,
        const solanatools::wallet::PublicKey& mint,
        std::vector<solanatools::wallet::PublicKey> signers = {}) {
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            add_signers({
                solanatools::transaction::AccountMeta::writable(source, false),
                solanatools::transaction::AccountMeta::read_only(mint, false),
                solanatools::transaction::AccountMeta::read_only(delegate_public_key, false)
            }, authority, signers),
            encode_amount_checked_instruction(13, amount, decimals)
        };
    }

    static solanatools::transaction::TransactionInstruction revoke(
        const solanatools::wallet::PublicKey& source,
        const solanatools::wallet::PublicKey& authority,
        std::vector<solanatools::wallet::PublicKey> signers = {}) {
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            add_signers({solanatools::transaction::AccountMeta::writable(source, false)}, authority, signers),
            {5}
        };
    }

    static solanatools::transaction::TransactionInstruction set_authority(
        const solanatools::wallet::PublicKey& account,
        AuthorityType authority_type,
        const solanatools::wallet::PublicKey& current_authority,
        std::optional<solanatools::wallet::PublicKey> new_authority = std::nullopt,
        std::vector<solanatools::wallet::PublicKey> signers = {}) {
        std::vector<std::uint8_t> data;
        data.reserve(35);
        solanatools::core::append_u8(data, 6);
        solanatools::core::append_u8(data, static_cast<std::uint8_t>(authority_type));
        solanatools::core::append_u8(data, new_authority.has_value() ? 1U : 0U);
        solanatools::core::append_bytes(data, new_authority.value_or(solanatools::wallet::PublicKey{}).bytes());

        return solanatools::transaction::TransactionInstruction{
            program_id(),
            add_signers({solanatools::transaction::AccountMeta::writable(account, false)}, current_authority, signers),
            std::move(data)
        };
    }

    static solanatools::transaction::TransactionInstruction burn(
        const solanatools::wallet::PublicKey& source,
        const solanatools::wallet::PublicKey& mint,
        std::uint64_t amount,
        const solanatools::wallet::PublicKey& authority,
        std::vector<solanatools::wallet::PublicKey> signers = {}) {
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            add_signers({
                solanatools::transaction::AccountMeta::writable(source, false),
                solanatools::transaction::AccountMeta::writable(mint, false)
            }, authority, signers),
            encode_amount_instruction(8, amount)
        };
    }

    static solanatools::transaction::TransactionInstruction burn_checked(
        const solanatools::wallet::PublicKey& mint,
        const solanatools::wallet::PublicKey& account,
        const solanatools::wallet::PublicKey& authority,
        std::uint64_t amount,
        std::uint8_t decimals,
        std::vector<solanatools::wallet::PublicKey> signers = {}) {
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            add_signers({
                solanatools::transaction::AccountMeta::writable(account, false),
                solanatools::transaction::AccountMeta::writable(mint, false)
            }, authority, signers),
            encode_amount_checked_instruction(15, amount, decimals)
        };
    }

    static solanatools::transaction::TransactionInstruction close_account(
        const solanatools::wallet::PublicKey& account,
        const solanatools::wallet::PublicKey& destination,
        const solanatools::wallet::PublicKey& authority,
        std::vector<solanatools::wallet::PublicKey> signers = {}) {
        return close_account(account, destination, authority, program_id(), signers);
    }

    static solanatools::transaction::TransactionInstruction close_account(
        const solanatools::wallet::PublicKey& account,
        const solanatools::wallet::PublicKey& destination,
        const solanatools::wallet::PublicKey& authority,
        const solanatools::wallet::PublicKey& token_program_id,
        std::vector<solanatools::wallet::PublicKey> signers) {
        return solanatools::transaction::TransactionInstruction{
            token_program_id,
            add_signers({
                solanatools::transaction::AccountMeta::writable(account, false),
                solanatools::transaction::AccountMeta::writable(destination, false)
            }, authority, signers),
            {9}
        };
    }

    static solanatools::transaction::TransactionInstruction freeze_account(
        const solanatools::wallet::PublicKey& account,
        const solanatools::wallet::PublicKey& mint,
        const solanatools::wallet::PublicKey& freeze_authority,
        std::vector<solanatools::wallet::PublicKey> signers = {}) {
        return freeze_account(account, mint, freeze_authority, program_id(), signers);
    }

    static solanatools::transaction::TransactionInstruction freeze_account(
        const solanatools::wallet::PublicKey& account,
        const solanatools::wallet::PublicKey& mint,
        const solanatools::wallet::PublicKey& freeze_authority,
        const solanatools::wallet::PublicKey& token_program_id,
        std::vector<solanatools::wallet::PublicKey> signers) {
        return solanatools::transaction::TransactionInstruction{
            token_program_id,
            add_signers({
                solanatools::transaction::AccountMeta::writable(account, false),
                solanatools::transaction::AccountMeta::read_only(mint, false)
            }, freeze_authority, signers),
            {10}
        };
    }

    static solanatools::transaction::TransactionInstruction thaw_account(
        const solanatools::wallet::PublicKey& account,
        const solanatools::wallet::PublicKey& mint,
        const solanatools::wallet::PublicKey& freeze_authority,
        std::vector<solanatools::wallet::PublicKey> signers = {}) {
        return thaw_account(account, mint, freeze_authority, program_id(), signers);
    }

    static solanatools::transaction::TransactionInstruction thaw_account(
        const solanatools::wallet::PublicKey& account,
        const solanatools::wallet::PublicKey& mint,
        const solanatools::wallet::PublicKey& freeze_authority,
        const solanatools::wallet::PublicKey& token_program_id,
        std::vector<solanatools::wallet::PublicKey> signers) {
        return solanatools::transaction::TransactionInstruction{
            token_program_id,
            add_signers({
                solanatools::transaction::AccountMeta::writable(account, false),
                solanatools::transaction::AccountMeta::read_only(mint, false)
            }, freeze_authority, signers),
            {11}
        };
    }

    static solanatools::transaction::TransactionInstruction sync_native(const solanatools::wallet::PublicKey& account) {
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {solanatools::transaction::AccountMeta::writable(account, false)},
            {17}
        };
    }

    static DecodedInstruction decode(
        const std::vector<std::uint8_t>& data,
        const std::vector<solanatools::wallet::PublicKey>& keys,
        const std::vector<std::uint8_t>& key_indices) {
        DecodedInstruction decoded{program_id(), "Token Program", "Unknown Instruction", {}, {}};
        if (data.empty()) {
            return decoded;
        }

        const auto instruction = data[0];
        switch (instruction) {
        case 0U:
            decoded.instruction_name = "Initialize Mint";
            if (key_indices.size() > 0U) {
                decoded.values.emplace("Mint", keys[key_indices[0]].to_base58());
            }
            if (data.size() >= 35U) {
                decoded.values.emplace("Decimals", data[1]);
                decoded.values.emplace("Mint Authority", solanatools::wallet::PublicKey(slice_key(data, 2)).to_base58());
                decoded.values.emplace("Has Freeze Authority", data[34] == 1U);
                if (data[34] == 1U && data.size() >= 67U) {
                    decoded.values.emplace("Freeze Authority", solanatools::wallet::PublicKey(slice_key(data, 35)).to_base58());
                }
            }
            break;
        case 1U:
            decoded.instruction_name = "Initialize Account";
            break;
        case 2U:
            decoded.instruction_name = "Initialize Multisig";
            if (data.size() >= 2U) {
                decoded.values.emplace("Required Signers", data[1]);
            }
            break;
        case 3U:
            decoded.instruction_name = "Transfer";
            add_amount(decoded, data);
            break;
        case 4U:
            decoded.instruction_name = "Approve";
            add_amount(decoded, data);
            break;
        case 5U:
            decoded.instruction_name = "Revoke";
            break;
        case 6U:
            decoded.instruction_name = "Set Authority";
            if (data.size() >= 3U) {
                decoded.values.emplace("Authority Type", authority_type_name(static_cast<AuthorityType>(data[1])));
                decoded.values.emplace("Has New Authority", data[2] == 1U);
                if (data[2] == 1U && data.size() >= 35U) {
                    decoded.values.emplace("New Authority", solanatools::wallet::PublicKey(slice_key(data, 3)).to_base58());
                }
            }
            break;
        case 7U:
            decoded.instruction_name = "Mint To";
            add_amount(decoded, data);
            break;
        case 8U:
            decoded.instruction_name = "Burn";
            add_amount(decoded, data);
            break;
        case 9U:
            decoded.instruction_name = "Close Account";
            break;
        case 10U:
            decoded.instruction_name = "Freeze Account";
            break;
        case 11U:
            decoded.instruction_name = "Thaw Account";
            break;
        case 12U:
            decoded.instruction_name = "Transfer Checked";
            add_amount_and_decimals(decoded, data);
            break;
        case 13U:
            decoded.instruction_name = "Approve Checked";
            add_amount_and_decimals(decoded, data);
            break;
        case 14U:
            decoded.instruction_name = "Mint To Checked";
            add_amount_and_decimals(decoded, data);
            break;
        case 15U:
            decoded.instruction_name = "Burn Checked";
            add_amount_and_decimals(decoded, data);
            break;
        case 17U:
            decoded.instruction_name = "Sync Native";
            break;
        default:
            break;
        }

        add_key(decoded, keys, key_indices, 0U, "Account 1");
        add_key(decoded, keys, key_indices, 1U, "Account 2");
        add_key(decoded, keys, key_indices, 2U, "Account 3");
        return decoded;
    }

private:
    static std::array<std::uint8_t, solanatools::wallet::PublicKey::length> slice_key(
        const std::vector<std::uint8_t>& data,
        std::size_t offset) {
        std::array<std::uint8_t, solanatools::wallet::PublicKey::length> value{};
        std::copy_n(data.begin() + static_cast<std::ptrdiff_t>(offset), value.size(), value.begin());
        return value;
    }

    static void add_amount(DecodedInstruction& decoded, const std::vector<std::uint8_t>& data) {
        if (data.size() >= 9U) {
            decoded.values.emplace("Amount", solanatools::core::read_u64_le(data, 1));
        }
    }

    static void add_amount_and_decimals(DecodedInstruction& decoded, const std::vector<std::uint8_t>& data) {
        add_amount(decoded, data);
        if (data.size() >= 10U) {
            decoded.values.emplace("Decimals", data[9]);
        }
    }

    static void add_key(
        DecodedInstruction& decoded,
        const std::vector<solanatools::wallet::PublicKey>& keys,
        const std::vector<std::uint8_t>& key_indices,
        std::size_t index,
        const char* label) {
        if (key_indices.size() > index) {
            decoded.values.emplace(label, keys[key_indices[index]].to_base58());
        }
    }

    static std::string authority_type_name(AuthorityType authority_type) {
        switch (authority_type) {
        case AuthorityType::MintTokens:
            return "MintTokens";
        case AuthorityType::FreezeAccount:
            return "FreezeAccount";
        case AuthorityType::AccountOwner:
            return "AccountOwner";
        case AuthorityType::CloseAccount:
            return "CloseAccount";
        default:
            return "Unknown";
        }
    }

    static std::vector<std::uint8_t> encode_amount_instruction(std::uint8_t instruction, std::uint64_t amount) {
        std::vector<std::uint8_t> data;
        data.reserve(9);
        solanatools::core::append_u8(data, instruction);
        solanatools::core::append_u64_le(data, amount);
        return data;
    }

    static std::vector<std::uint8_t> encode_amount_checked_instruction(
        std::uint8_t instruction,
        std::uint64_t amount,
        std::uint8_t decimals) {
        std::vector<std::uint8_t> data = encode_amount_instruction(instruction, amount);
        solanatools::core::append_u8(data, decimals);
        return data;
    }

    static std::vector<solanatools::transaction::AccountMeta> add_signers(
        std::vector<solanatools::transaction::AccountMeta> keys,
        const solanatools::wallet::PublicKey& authority,
        const std::vector<solanatools::wallet::PublicKey>& signers) {
        if (!signers.empty()) {
            keys.push_back(solanatools::transaction::AccountMeta::read_only(authority, false));
            for (const auto& signer : signers) {
                keys.push_back(solanatools::transaction::AccountMeta::read_only(signer, true));
            }
        } else {
            keys.push_back(solanatools::transaction::AccountMeta::read_only(authority, true));
        }
        return keys;
    }
};

} // namespace programs
} // namespace solanatools