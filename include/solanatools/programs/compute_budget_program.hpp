#pragma once

#include <string>

#include "decoded_instruction.hpp"
#include "../core/bytes.hpp"
#include "../transaction/instruction.hpp"

namespace solanatools {
namespace programs {

class ComputeBudgetProgram {
public:
    static solanatools::wallet::PublicKey program_id() {
        return solanatools::wallet::PublicKey("ComputeBudget111111111111111111111111111111");
    }

    static transaction::TransactionInstruction set_compute_unit_limit(std::uint32_t units) {
        std::vector<std::uint8_t> data;
        solanatools::core::append_u8(data, 2);
        solanatools::core::append_u64_le(data, units);
        return solanatools::transaction::TransactionInstruction{program_id(), {}, std::move(data)};
    }

    static transaction::TransactionInstruction set_compute_unit_price(std::uint64_t micro_lamports) {
        std::vector<std::uint8_t> data;
        solanatools::core::append_u8(data, 3);
        solanatools::core::append_u64_le(data, micro_lamports);
        return solanatools::transaction::TransactionInstruction{program_id(), {}, std::move(data)};
    }

    static DecodedInstruction decode(
        const std::vector<std::uint8_t>& data,
        const std::vector<solanatools::wallet::PublicKey>&,
        const std::vector<std::uint8_t>&) {
        DecodedInstruction decoded{program_id(), "Compute Budget Program", "Unknown Instruction", {}, {}};
        if (data.empty()) {
            return decoded;
        }

        switch (data[0]) {
        case 2U:
            decoded.instruction_name = "Set Compute Unit Limit";
            if (data.size() >= 9U) {
                decoded.values.emplace("Units", solanatools::core::read_u64_le(data, 1));
            }
            break;
        case 3U:
            decoded.instruction_name = "Set Compute Unit Price";
            if (data.size() >= 9U) {
                decoded.values.emplace("Micro Lamports", solanatools::core::read_u64_le(data, 1));
            }
            break;
        default:
            break;
        }

        return decoded;
    }
};

} // namespace programs
} // namespace solanatools