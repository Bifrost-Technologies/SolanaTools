#pragma once

#include <functional>
#include <unordered_map>
#include <vector>

#include "account_compression_program.hpp"
#include "address_lookup_table_program.hpp"
#include "associated_token_account_program.hpp"
#include "compute_budget_program.hpp"
#include "../core/base58.hpp"
#include "../rpc/types.hpp"
#include "../transaction/instruction.hpp"
#include "bpf_loader_program.hpp"
#include "decoded_instruction.hpp"
#include "memo_program.hpp"
#include "shared_memory_program.hpp"
#include "stake_program.hpp"
#include "system_program.hpp"
#include "token_program.hpp"

namespace solanatools {
namespace programs {

class InstructionDecoder {
public:
    using DecodeMethod = std::function<DecodedInstruction(const std::vector<std::uint8_t>&, const std::vector<solanatools::wallet::PublicKey>&, const std::vector<std::uint8_t>&)>;

    static void register_decoder(const solanatools::wallet::PublicKey& program_key, DecodeMethod decode_method) {
        registry()[program_key.to_base58()] = std::move(decode_method);
    }

    static DecodedInstruction decode(
        const solanatools::wallet::PublicKey& program_key,
        const std::vector<std::uint8_t>& data,
        const std::vector<solanatools::wallet::PublicKey>& keys,
        const std::vector<std::uint8_t>& key_indices) {
        ensure_default_decoders();
        const auto found = registry().find(program_key.to_base58());
        if (found == registry().end()) {
            return decode_unknown(program_key, solanatools::core::base58_encode(data), keys, key_indices);
        }
        return found->second(data, keys, key_indices);
    }

    static DecodedInstruction decode(const solanatools::transaction::TransactionInstruction& instruction) {
        ensure_default_decoders();
        std::vector<solanatools::wallet::PublicKey> keys;
        keys.reserve(instruction.keys.size());
        std::vector<std::uint8_t> key_indices;
        key_indices.reserve(instruction.keys.size());
        for (std::size_t index = 0; index < instruction.keys.size(); ++index) {
            keys.push_back(instruction.keys[index].public_key);
            key_indices.push_back(static_cast<std::uint8_t>(index));
        }
        return decode(instruction.program_id, instruction.data, keys, key_indices);
    }

    static std::vector<DecodedInstruction> decode_instructions(const std::vector<solanatools::transaction::TransactionInstruction>& instructions) {
        ensure_default_decoders();
        std::vector<DecodedInstruction> decoded;
        decoded.reserve(instructions.size());
        for (const auto& instruction : instructions) {
            decoded.push_back(decode(instruction));
        }
        return decoded;
    }

    static std::vector<DecodedInstruction> decode_instructions(const solanatools::rpc::TransactionMessageInfo& message) {
        ensure_default_decoders();
        std::vector<solanatools::wallet::PublicKey> account_keys;
        account_keys.reserve(message.account_keys.size());
        for (const auto& account_key : message.account_keys) {
            account_keys.emplace_back(account_key);
        }

        std::vector<DecodedInstruction> decoded;
        decoded.reserve(message.instructions.size());
        for (const auto& instruction : message.instructions) {
            std::vector<std::uint8_t> key_indices;
            key_indices.reserve(instruction.accounts.size());
            for (const auto account : instruction.accounts) {
                key_indices.push_back(static_cast<std::uint8_t>(account));
            }
            decoded.push_back(decode(
                account_keys[static_cast<std::size_t>(instruction.program_id_index)],
                solanatools::core::base58_decode(instruction.data),
                account_keys,
                key_indices));
        }
        return decoded;
    }

    static std::vector<DecodedInstruction> decode_instructions(const solanatools::rpc::TransactionInfo& transaction) {
        return decode_instructions(transaction.message);
    }

    static std::vector<DecodedInstruction> decode_instructions(const solanatools::rpc::TransactionMetaSlotInfo& transaction) {
        auto decoded = decode_instructions(transaction.transaction.message);
        attach_inner_instructions(decoded, transaction.transaction.message.account_keys, transaction.meta.inner_instructions);
        return decoded;
    }

    static std::vector<DecodedInstruction> decode_instructions(const solanatools::rpc::BlockTransactionInfo& transaction) {
        auto decoded = decode_instructions(transaction.transaction.message);
        attach_inner_instructions(decoded, transaction.transaction.message.account_keys, transaction.meta.inner_instructions);
        return decoded;
    }

private:
    static std::unordered_map<std::string, DecodeMethod>& registry() {
        static std::unordered_map<std::string, DecodeMethod> value;
        return value;
    }

    static void ensure_default_decoders() {
        static const bool initialized = [] {
            register_decoder(MemoProgram::program_id(), MemoProgram::decode);
            register_decoder(BPFLoaderProgram::program_id(), BPFLoaderProgram::decode);
            register_decoder(ComputeBudgetProgram::program_id(), ComputeBudgetProgram::decode);
            register_decoder(SystemProgram::program_id(), SystemProgram::decode);
            register_decoder(TokenProgram::program_id(), TokenProgram::decode);
            register_decoder(AssociatedTokenAccountProgram::program_id(), AssociatedTokenAccountProgram::decode);
            register_decoder(AddressLookupTableProgram::program_id(), AddressLookupTableProgram::decode);
            register_decoder(SharedMemoryProgram::program_id(), SharedMemoryProgram::decode);
            register_decoder(StakeProgram::program_id(), StakeProgram::decode);
            register_decoder(AccountCompressionProgram::program_id(), AccountCompressionProgram::decode);
            return true;
        }();
        (void)initialized;
    }

    static DecodedInstruction decode_unknown(
        const solanatools::wallet::PublicKey& program_key,
        const std::string& encoded_data,
        const std::vector<solanatools::wallet::PublicKey>& keys,
        const std::vector<std::uint8_t>& key_indices) {
        DecodedInstruction decoded{program_key, "Unknown", "Unknown", {}, {}};
        decoded.values.emplace("Data", encoded_data);
        for (std::size_t index = 0; index < key_indices.size(); ++index) {
            decoded.values.emplace("Account " + std::to_string(index + 1U), keys[key_indices[index]].to_base58());
        }
        return decoded;
    }

    static void attach_inner_instructions(
        std::vector<DecodedInstruction>& decoded,
        const std::vector<std::string>& account_keys,
        const std::vector<solanatools::rpc::InnerInstructionInfo>& inner_instructions) {
        std::vector<solanatools::wallet::PublicKey> public_keys;
        public_keys.reserve(account_keys.size());
        for (const auto& key : account_keys) {
            public_keys.emplace_back(key);
        }

        for (const auto& inner_group : inner_instructions) {
            if (inner_group.index >= decoded.size()) {
                continue;
            }
            for (const auto& inner_instruction : inner_group.instructions) {
                std::vector<std::uint8_t> key_indices;
                key_indices.reserve(inner_instruction.accounts.size());
                for (const auto account : inner_instruction.accounts) {
                    key_indices.push_back(static_cast<std::uint8_t>(account));
                }
                decoded[static_cast<std::size_t>(inner_group.index)].inner_instructions.push_back(decode(
                    public_keys[static_cast<std::size_t>(inner_instruction.program_id_index)],
                    solanatools::core::base58_decode(inner_instruction.data),
                    public_keys,
                    key_indices));
            }
        }
    }
};

} // namespace programs
} // namespace solanatools