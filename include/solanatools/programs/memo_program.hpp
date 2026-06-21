#pragma once

#include <string>
#include <vector>

#include "decoded_instruction.hpp"
#include "../transaction/instruction.hpp"

namespace solanatools {
namespace programs {

class MemoProgram {
public:
    static solanatools::wallet::PublicKey program_id() {
        return solanatools::wallet::PublicKey("Memo1UhkJRfHyvLMcVucJwxXeuD728EqVDDwQDxFMNo");
    }

    static solanatools::wallet::PublicKey program_id_v2() {
        return solanatools::wallet::PublicKey("MemoSq4gqABAXKb96qnH8TysNcWxMyWCqXgDLGmfcHr");
    }

    static solanatools::transaction::TransactionInstruction new_memo(const solanatools::wallet::PublicKey& signer, const std::string& memo) {
        std::vector<std::uint8_t> data(memo.begin(), memo.end());
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {solanatools::transaction::AccountMeta::read_only(signer, true)},
            std::move(data)
        };
    }

    static DecodedInstruction decode(
        const std::vector<std::uint8_t>& data,
        const std::vector<solanatools::wallet::PublicKey>& keys,
        const std::vector<std::uint8_t>& key_indices) {
        DecodedInstruction decoded{program_id(), "Memo Program", "New Memo", {}, {}};
        if (!key_indices.empty()) {
            decoded.values.emplace("Signer", keys[key_indices[0]].to_base58());
        }
        decoded.values.emplace("Memo", std::string(data.begin(), data.end()));
        return decoded;
    }
};

} // namespace programs
} // namespace solanatools