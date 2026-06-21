#pragma once

#include <vector>

#include "decoded_instruction.hpp"
#include "../core/bytes.hpp"
#include "../transaction/instruction.hpp"
#include "system_program.hpp"

namespace solanatools {
namespace programs {

class AddressLookupTableProgram {
public:
    static solanatools::wallet::PublicKey program_id() {
        return solanatools::wallet::PublicKey("AddressLookupTab1e1111111111111111111111111");
    }

    static solanatools::transaction::TransactionInstruction create_address_lookup_table(
        const solanatools::wallet::PublicKey& authority,
        const solanatools::wallet::PublicKey& payer,
        const solanatools::wallet::PublicKey& lookup_table,
        std::uint8_t bump,
        std::uint64_t recent_slot) {
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 0U);
        solanatools::core::append_u64_le(data, recent_slot);
        solanatools::core::append_u8(data, bump);
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(lookup_table, false),
                solanatools::transaction::AccountMeta::read_only(authority, false),
                solanatools::transaction::AccountMeta::writable(payer, true),
                solanatools::transaction::AccountMeta::read_only(SystemProgram::program_id(), false)
            },
            std::move(data)
        };
    }

    static solanatools::transaction::TransactionInstruction freeze_lookup_table(
        const solanatools::wallet::PublicKey& lookup_table,
        const solanatools::wallet::PublicKey& authority) {
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 1U);
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(lookup_table, false),
                solanatools::transaction::AccountMeta::read_only(authority, true)
            },
            std::move(data)
        };
    }

    static solanatools::transaction::TransactionInstruction extend_lookup_table(
        const solanatools::wallet::PublicKey& lookup_table,
        const solanatools::wallet::PublicKey& authority,
        const solanatools::wallet::PublicKey& payer,
        const std::vector<solanatools::wallet::PublicKey>& addresses) {
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 2U);
        solanatools::core::append_u64_le(data, static_cast<std::uint64_t>(addresses.size()));
        for (const auto& address : addresses) {
            solanatools::core::append_bytes(data, address.bytes());
        }
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(lookup_table, false),
                solanatools::transaction::AccountMeta::read_only(authority, true),
                solanatools::transaction::AccountMeta::writable(payer, true),
                solanatools::transaction::AccountMeta::read_only(SystemProgram::program_id(), false)
            },
            std::move(data)
        };
    }

    static solanatools::transaction::TransactionInstruction deactivate_lookup_table(
        const solanatools::wallet::PublicKey& lookup_table,
        const solanatools::wallet::PublicKey& authority) {
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 3U);
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(lookup_table, false),
                solanatools::transaction::AccountMeta::read_only(authority, true)
            },
            std::move(data)
        };
    }

    static solanatools::transaction::TransactionInstruction close_lookup_table(
        const solanatools::wallet::PublicKey& lookup_table,
        const solanatools::wallet::PublicKey& authority,
        const solanatools::wallet::PublicKey& recipient) {
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 4U);
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(lookup_table, false),
                solanatools::transaction::AccountMeta::read_only(authority, true),
                solanatools::transaction::AccountMeta::writable(recipient, false)
            },
            std::move(data)
        };
    }

    static DecodedInstruction decode(
        const std::vector<std::uint8_t>& data,
        const std::vector<solanatools::wallet::PublicKey>& keys,
        const std::vector<std::uint8_t>& key_indices) {
        DecodedInstruction decoded{program_id(), "Address Lookup Table Program", "Unknown Instruction", {}, {}};
        if (data.size() < 4U) {
            return decoded;
        }

        const auto instruction = solanatools::core::read_u32_le(data);
        switch (instruction) {
        case 0U:
            decoded.instruction_name = "Create Lookup Table";
            if (key_indices.size() > 0U) {
                decoded.values.emplace("Lookup Table", keys[key_indices[0]].to_base58());
            }
            if (key_indices.size() > 1U) {
                decoded.values.emplace("Authority", keys[key_indices[1]].to_base58());
            }
            if (key_indices.size() > 2U) {
                decoded.values.emplace("Payer", keys[key_indices[2]].to_base58());
            }
            if (data.size() >= 13U) {
                decoded.values.emplace("Recent Slot", solanatools::core::read_u64_le(data, 4));
                decoded.values.emplace("Bump", data[12]);
            }
            break;
        case 1U:
            decoded.instruction_name = "Freeze Lookup Table";
            break;
        case 2U:
            decoded.instruction_name = "Extend Lookup Table";
            if (data.size() >= 12U) {
                const auto address_count = solanatools::core::read_u64_le(data, 4);
                decoded.values.emplace("Address Count", address_count);
            }
            break;
        case 3U:
            decoded.instruction_name = "Deactivate Lookup Table";
            break;
        case 4U:
            decoded.instruction_name = "Close Lookup Table";
            if (key_indices.size() > 2U) {
                decoded.values.emplace("Recipient", keys[key_indices[2]].to_base58());
            }
            break;
        default:
            break;
        }

        if (key_indices.size() > 0U && !decoded.values.contains("Lookup Table")) {
            decoded.values.emplace("Lookup Table", keys[key_indices[0]].to_base58());
        }
        if (key_indices.size() > 1U && !decoded.values.contains("Authority")) {
            decoded.values.emplace("Authority", keys[key_indices[1]].to_base58());
        }
        return decoded;
    }
};

} // namespace programs
} // namespace solanatools