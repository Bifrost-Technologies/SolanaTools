#pragma once

#include <vector>

#include "decoded_instruction.hpp"
#include "../core/bytes.hpp"
#include "../transaction/instruction.hpp"

namespace solanatools {
namespace programs {

class SharedMemoryProgram {
public:
    static solanatools::wallet::PublicKey program_id() {
        return solanatools::wallet::PublicKey("shmem4EWT2sPdVGvTZCzXXRAURL9G5vpPxNwSeKhHUL");
    }

    static solanatools::transaction::TransactionInstruction write(
        const solanatools::wallet::PublicKey& destination,
        const std::vector<std::uint8_t>& payload,
        std::uint64_t offset) {
        std::vector<std::uint8_t> data;
        solanatools::core::append_u64_le(data, offset);
        solanatools::core::append_bytes(data, payload);
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {solanatools::transaction::AccountMeta::writable(destination, false)},
            std::move(data)
        };
    }

    static DecodedInstruction decode(
        const std::vector<std::uint8_t>& data,
        const std::vector<solanatools::wallet::PublicKey>& keys,
        const std::vector<std::uint8_t>& key_indices) {
        DecodedInstruction decoded{program_id(), "Shared Memory Program", "Write", {}, {}};
        if (key_indices.size() > 0U) {
            decoded.values.emplace("Destination", keys[key_indices[0]].to_base58());
        }
        if (data.size() >= 8U) {
            decoded.values.emplace("Offset", solanatools::core::read_u64_le(data, 0));
            std::vector<std::uint8_t> payload(data.begin() + 8, data.end());
            decoded.values.emplace("Data", payload);
        }
        return decoded;
    }
};

} // namespace programs
} // namespace solanatools