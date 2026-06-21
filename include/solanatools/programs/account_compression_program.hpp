#pragma once

#include <stdexcept>
#include <vector>

#include "decoded_instruction.hpp"
#include "../core/bytes.hpp"
#include "../transaction/instruction.hpp"

namespace solanatools {
namespace programs {

class AccountCompressionProgram {
public:
    static solanatools::wallet::PublicKey program_id() {
        return solanatools::wallet::PublicKey("compr6CUsB5m2jS4Y3831ztGSTnDpnKJTKS95d64XVq");
    }

    static solanatools::wallet::PublicKey config_id() {
        return solanatools::wallet::PublicKey("ComprConfig11111111111111111111111111111111");
    }

    static solanatools::transaction::TransactionInstruction append(
        const solanatools::wallet::PublicKey& merkle_tree,
        const solanatools::wallet::PublicKey& authority,
        const std::vector<std::uint8_t>& leaf) {
        ensure_32_bytes(leaf, "leaf");
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 0U);
        solanatools::core::append_bytes(data, leaf);
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(authority, true),
                solanatools::transaction::AccountMeta::writable(merkle_tree, false)
            },
            std::move(data)
        };
    }

    static solanatools::transaction::TransactionInstruction close_empty_tree(
        const solanatools::wallet::PublicKey& merkle_tree,
        const solanatools::wallet::PublicKey& authority,
        const solanatools::wallet::PublicKey& recipient) {
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 1U);
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(merkle_tree, false),
                solanatools::transaction::AccountMeta::writable(authority, true),
                solanatools::transaction::AccountMeta::read_only(recipient, false)
            },
            std::move(data)
        };
    }

    static solanatools::transaction::TransactionInstruction init_empty_merkle_tree(
        const solanatools::wallet::PublicKey& merkle_tree,
        const solanatools::wallet::PublicKey& authority,
        std::uint8_t max_depth,
        std::uint8_t max_buffer_size) {
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 2U);
        solanatools::core::append_u8(data, max_depth);
        solanatools::core::append_u8(data, max_buffer_size);
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(merkle_tree, false),
                solanatools::transaction::AccountMeta::writable(authority, true)
            },
            std::move(data)
        };
    }

    static solanatools::transaction::TransactionInstruction replace_leaf(
        const solanatools::wallet::PublicKey& merkle_tree,
        const solanatools::wallet::PublicKey& authority,
        const std::vector<std::uint8_t>& new_leaf,
        const std::vector<std::uint8_t>& previous_leaf,
        const std::vector<std::uint8_t>& root,
        std::uint32_t index) {
        ensure_32_bytes(new_leaf, "new_leaf");
        ensure_32_bytes(previous_leaf, "previous_leaf");
        ensure_32_bytes(root, "root");
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 3U);
        solanatools::core::append_bytes(data, root);
        solanatools::core::append_bytes(data, previous_leaf);
        solanatools::core::append_bytes(data, new_leaf);
        solanatools::core::append_u32_le(data, index);
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(merkle_tree, false),
                solanatools::transaction::AccountMeta::writable(authority, true)
            },
            std::move(data)
        };
    }

    static solanatools::transaction::TransactionInstruction insert_or_append(
        const solanatools::wallet::PublicKey& merkle_tree,
        const solanatools::wallet::PublicKey& authority,
        const std::vector<std::uint8_t>& leaf,
        const std::vector<std::uint8_t>& root,
        std::uint32_t index) {
        ensure_32_bytes(leaf, "leaf");
        ensure_32_bytes(root, "root");
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 4U);
        solanatools::core::append_bytes(data, root);
        solanatools::core::append_bytes(data, leaf);
        solanatools::core::append_u32_le(data, index);
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(merkle_tree, false),
                solanatools::transaction::AccountMeta::writable(authority, true)
            },
            std::move(data)
        };
    }

    static solanatools::transaction::TransactionInstruction transfer_authority(
        const solanatools::wallet::PublicKey& merkle_tree,
        const solanatools::wallet::PublicKey& authority,
        const solanatools::wallet::PublicKey& new_authority) {
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 5U);
        solanatools::core::append_bytes(data, new_authority.bytes());
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(merkle_tree, false),
                solanatools::transaction::AccountMeta::writable(authority, true),
                solanatools::transaction::AccountMeta::read_only(new_authority, false)
            },
            std::move(data)
        };
    }

    static solanatools::transaction::TransactionInstruction verify_leaf(
        const solanatools::wallet::PublicKey& merkle_tree,
        const solanatools::wallet::PublicKey& authority,
        const std::vector<std::uint8_t>& root,
        const std::vector<std::uint8_t>& leaf,
        std::uint32_t index) {
        ensure_32_bytes(root, "root");
        ensure_32_bytes(leaf, "leaf");
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 6U);
        solanatools::core::append_bytes(data, root);
        solanatools::core::append_bytes(data, leaf);
        solanatools::core::append_u32_le(data, index);
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(merkle_tree, false),
                solanatools::transaction::AccountMeta::writable(authority, true)
            },
            std::move(data)
        };
    }

    static DecodedInstruction decode(
        const std::vector<std::uint8_t>& data,
        const std::vector<solanatools::wallet::PublicKey>& keys,
        const std::vector<std::uint8_t>& key_indices) {
        DecodedInstruction decoded{program_id(), "Account Compression Program", "Unknown Instruction", {}, {}};
        if (data.size() < 4U) {
            return decoded;
        }

        const auto instruction = solanatools::core::read_u32_le(data);
        switch (instruction) {
        case 0U:
            decoded.instruction_name = "Append";
            break;
        case 1U:
            decoded.instruction_name = "Close Empty Tree";
            break;
        case 2U:
            decoded.instruction_name = "Init Empty Merkle Tree";
            if (data.size() >= 6U) {
                decoded.values.emplace("Max Depth", data[4]);
                decoded.values.emplace("Max Buffer Size", data[5]);
            }
            break;
        case 3U:
            decoded.instruction_name = "Replace Leaf";
            if (data.size() >= 104U) {
                decoded.values.emplace("Index", solanatools::core::read_u32_le(data, 100));
            }
            break;
        case 4U:
            decoded.instruction_name = "Insert Or Append";
            if (data.size() >= 72U) {
                decoded.values.emplace("Index", solanatools::core::read_u32_le(data, 68));
            }
            break;
        case 5U:
            decoded.instruction_name = "Transfer Authority";
            break;
        case 6U:
            decoded.instruction_name = "Verify Leaf";
            if (data.size() >= 72U) {
                decoded.values.emplace("Index", solanatools::core::read_u32_le(data, 68));
            }
            break;
        default:
            break;
        }

        if (key_indices.size() > 0U) {
            decoded.values.emplace("Merkle Tree", keys[key_indices[0]].to_base58());
        }
        if (key_indices.size() > 1U) {
            decoded.values.emplace("Authority", keys[key_indices[1]].to_base58());
        }
        return decoded;
    }

private:
    static void ensure_32_bytes(const std::vector<std::uint8_t>& bytes, const char* name) {
        if (bytes.size() != 32U) {
            throw std::invalid_argument(std::string{name} + " must be 32 bytes");
        }
    }
};

} // namespace programs
} // namespace solanatools