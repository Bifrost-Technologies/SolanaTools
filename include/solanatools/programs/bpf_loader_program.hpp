#pragma once

#include <optional>
#include <vector>

#include "../core/bytes.hpp"
#include "../transaction/instruction.hpp"
#include "decoded_instruction.hpp"
#include "sys_vars.hpp"
#include "system_program.hpp"

namespace solanatools {
namespace programs {

class BPFLoaderProgram {
public:
    static solanatools::wallet::PublicKey program_id() {
        return solanatools::wallet::PublicKey("BPFLoaderUpgradeab1e11111111111111111111111");
    }

    static solanatools::transaction::TransactionInstruction initialize_buffer(
        const solanatools::wallet::PublicKey& source_account,
        const std::optional<solanatools::wallet::PublicKey>& authority = std::nullopt) {
        std::vector<solanatools::transaction::AccountMeta> keys{
            solanatools::transaction::AccountMeta::writable(source_account, false)
        };
        if (authority.has_value()) {
            keys.push_back(solanatools::transaction::AccountMeta::read_only(*authority, false));
        }

        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 0U);
        return solanatools::transaction::TransactionInstruction{program_id(), std::move(keys), std::move(data)};
    }

    static solanatools::transaction::TransactionInstruction write(
        const solanatools::wallet::PublicKey& buffer_account,
        const solanatools::wallet::PublicKey& buffer_authority,
        const std::vector<std::uint8_t>& bytes,
        std::uint32_t offset) {
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 1U);
        solanatools::core::append_u32_le(data, offset);
        solanatools::core::append_u64_le(data, static_cast<std::uint64_t>(bytes.size()));
        solanatools::core::append_bytes(data, bytes);
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(buffer_account, false),
                solanatools::transaction::AccountMeta::read_only(buffer_authority, true)
            },
            std::move(data)
        };
    }

    static solanatools::transaction::TransactionInstruction deploy_with_max_data_len(
        const solanatools::wallet::PublicKey& payer,
        const solanatools::wallet::PublicKey& program_data_account,
        const solanatools::wallet::PublicKey& program_account,
        const solanatools::wallet::PublicKey& buffer_account,
        const solanatools::wallet::PublicKey& authority,
        std::uint64_t max_data_length) {
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 2U);
        solanatools::core::append_u64_le(data, max_data_length);
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::read_only(payer, true),
                solanatools::transaction::AccountMeta::writable(program_data_account, false),
                solanatools::transaction::AccountMeta::writable(program_account, false),
                solanatools::transaction::AccountMeta::writable(buffer_account, false),
                solanatools::transaction::AccountMeta::read_only(SysVars::rent(), false),
                solanatools::transaction::AccountMeta::read_only(SysVars::clock(), false),
                solanatools::transaction::AccountMeta::read_only(SystemProgram::program_id(), false),
                solanatools::transaction::AccountMeta::read_only(authority, true)
            },
            std::move(data)
        };
    }

    static solanatools::transaction::TransactionInstruction upgrade(
        const solanatools::wallet::PublicKey& program_data_account,
        const solanatools::wallet::PublicKey& program_account,
        const solanatools::wallet::PublicKey& buffer_account,
        const solanatools::wallet::PublicKey& spill_account,
        const solanatools::wallet::PublicKey& authority) {
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 3U);
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(program_data_account, false),
                solanatools::transaction::AccountMeta::writable(program_account, false),
                solanatools::transaction::AccountMeta::writable(buffer_account, false),
                solanatools::transaction::AccountMeta::writable(spill_account, false),
                solanatools::transaction::AccountMeta::read_only(SysVars::rent(), false),
                solanatools::transaction::AccountMeta::read_only(SysVars::clock(), false),
                solanatools::transaction::AccountMeta::read_only(authority, true)
            },
            std::move(data)
        };
    }

    static solanatools::transaction::TransactionInstruction set_authority(
        const solanatools::wallet::PublicKey& buffer_or_program_data_account,
        const solanatools::wallet::PublicKey& authority,
        const std::optional<solanatools::wallet::PublicKey>& new_authority = std::nullopt) {
        std::vector<solanatools::transaction::AccountMeta> keys{
            solanatools::transaction::AccountMeta::writable(buffer_or_program_data_account, false),
            solanatools::transaction::AccountMeta::read_only(authority, true)
        };
        if (new_authority.has_value()) {
            keys.push_back(solanatools::transaction::AccountMeta::read_only(*new_authority, false));
        }

        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 4U);
        return solanatools::transaction::TransactionInstruction{program_id(), std::move(keys), std::move(data)};
    }

    static solanatools::transaction::TransactionInstruction close(
        const solanatools::wallet::PublicKey& account_to_close,
        const solanatools::wallet::PublicKey& deposit_account,
        const std::optional<solanatools::wallet::PublicKey>& associated_program_account = std::nullopt,
        const std::optional<solanatools::wallet::PublicKey>& authority = std::nullopt) {
        std::vector<solanatools::transaction::AccountMeta> keys{
            solanatools::transaction::AccountMeta::writable(account_to_close, false),
            solanatools::transaction::AccountMeta::writable(deposit_account, false)
        };
        if (authority.has_value()) {
            keys.push_back(solanatools::transaction::AccountMeta::read_only(*authority, true));
        }
        if (associated_program_account.has_value()) {
            keys.push_back(solanatools::transaction::AccountMeta::writable(*associated_program_account, false));
        }

        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 5U);
        return solanatools::transaction::TransactionInstruction{program_id(), std::move(keys), std::move(data)};
    }

    static DecodedInstruction decode(
        const std::vector<std::uint8_t>& data,
        const std::vector<solanatools::wallet::PublicKey>& keys,
        const std::vector<std::uint8_t>& key_indices) {
        DecodedInstruction decoded{
            program_id(),
            "BPF Loader Program",
            "Unknown Instruction",
            {},
            {}
        };

        if (data.size() < 4U) {
            return decoded;
        }

        const auto instruction = solanatools::core::read_u32_le(data);
        switch (instruction) {
        case 0U:
            decoded.instruction_name = "Initialize";
            if (!key_indices.empty()) {
                decoded.values.emplace("Buffer Account", keys[key_indices[0]].to_base58());
            }
            if (key_indices.size() > 1U) {
                decoded.values.emplace("Authority", keys[key_indices[1]].to_base58());
            }
            break;
        case 1U:
            decoded.instruction_name = "Write";
            if (!key_indices.empty()) {
                decoded.values.emplace("Buffer Account", keys[key_indices[0]].to_base58());
            }
            if (key_indices.size() > 1U) {
                decoded.values.emplace("Authority", keys[key_indices[1]].to_base58());
            }
            if (data.size() >= 16U) {
                decoded.values.emplace("Offset", solanatools::core::read_u32_le(data, 4));
                const auto byte_count = solanatools::core::read_u64_le(data, 8);
                std::vector<std::uint8_t> payload;
                if (data.size() >= 16U + byte_count) {
                    payload.insert(payload.end(), data.begin() + 16, data.begin() + 16 + static_cast<std::size_t>(byte_count));
                }
                decoded.values.emplace("Data", payload);
            }
            break;
        case 2U:
            decoded.instruction_name = "Deploy With Max Data Length";
            if (data.size() >= 12U) {
                decoded.values.emplace("Max Data Length", solanatools::core::read_u64_le(data, 4));
            }
            break;
        case 3U:
            decoded.instruction_name = "Upgrade";
            break;
        case 4U:
            decoded.instruction_name = "SetAuthority";
            break;
        case 5U:
            decoded.instruction_name = "Close";
            break;
        default:
            break;
        }

        return decoded;
    }
};

} // namespace programs
} // namespace solanatools