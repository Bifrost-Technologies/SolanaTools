#pragma once

#include "decoded_instruction.hpp"
#include "../core/bytes.hpp"
#include "../transaction/instruction.hpp"

namespace solanatools {
namespace programs {

class SystemProgram {
public:
    static solanatools::wallet::PublicKey program_id() {
        return solanatools::wallet::PublicKey("11111111111111111111111111111111");
    }

    static solanatools::transaction::TransactionInstruction transfer(
        const solanatools::wallet::PublicKey& from,
        const solanatools::wallet::PublicKey& to,
        std::uint64_t lamports) {
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 2);
        solanatools::core::append_u64_le(data, lamports);
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(from, true),
                solanatools::transaction::AccountMeta::writable(to, false)
            },
            std::move(data)
        };
    }

    static DecodedInstruction decode(
        const std::vector<std::uint8_t>& data,
        const std::vector<solanatools::wallet::PublicKey>& keys,
        const std::vector<std::uint8_t>& key_indices) {
        DecodedInstruction decoded{program_id(), "System Program", "Unknown Instruction", {}, {}};
        if (data.size() < 4U) {
            return decoded;
        }

        const auto instruction = solanatools::core::read_u32_le(data);
        if (instruction == 2U) {
            decoded.instruction_name = "Transfer";
            if (key_indices.size() > 0U) {
                decoded.values.emplace("From", keys[key_indices[0]].to_base58());
            }
            if (key_indices.size() > 1U) {
                decoded.values.emplace("To", keys[key_indices[1]].to_base58());
            }
            if (data.size() >= 12U) {
                decoded.values.emplace("Lamports", solanatools::core::read_u64_le(data, 4));
            }
        }
        return decoded;
    }
};

} // namespace programs
} // namespace solanatools