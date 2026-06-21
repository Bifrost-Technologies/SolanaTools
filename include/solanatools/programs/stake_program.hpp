#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "decoded_instruction.hpp"
#include "../core/bytes.hpp"
#include "../transaction/instruction.hpp"
#include "sys_vars.hpp"

namespace solanatools {
namespace programs {

class StakeProgram {
public:
    struct Authorized {
        solanatools::wallet::PublicKey staker;
        solanatools::wallet::PublicKey withdrawer;
    };

    struct Lockup {
        std::int64_t unix_timestamp{};
        std::uint64_t epoch{};
        std::optional<solanatools::wallet::PublicKey> custodian{std::nullopt};
    };

    enum class StakeAuthorize : std::uint32_t {
        Staker = 0,
        Withdrawer = 1
    };

    static constexpr int stake_account_data_size = 200;

    static solanatools::wallet::PublicKey program_id() {
        return solanatools::wallet::PublicKey("Stake11111111111111111111111111111111111111");
    }

    static solanatools::wallet::PublicKey config_id() {
        return solanatools::wallet::PublicKey("StakeConfig11111111111111111111111111111111");
    }

    static solanatools::transaction::TransactionInstruction initialize(
        const solanatools::wallet::PublicKey& stake_pubkey,
        const Authorized& authorized,
        const Lockup& lockup) {
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 0U);
        solanatools::core::append_bytes(data, authorized.staker.bytes());
        solanatools::core::append_bytes(data, authorized.withdrawer.bytes());
        append_i64_le(data, lockup.unix_timestamp);
        solanatools::core::append_u64_le(data, lockup.epoch);
        solanatools::core::append_bytes(data, lockup_custodian(lockup).bytes());
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(stake_pubkey, false),
                solanatools::transaction::AccountMeta::read_only(SysVars::rent(), false)
            },
            std::move(data)
        };
    }

    static solanatools::transaction::TransactionInstruction authorize(
        const solanatools::wallet::PublicKey& stake_pubkey,
        const solanatools::wallet::PublicKey& authorized_pubkey,
        const solanatools::wallet::PublicKey& new_authorized_pubkey,
        StakeAuthorize stake_authorize,
        const std::optional<solanatools::wallet::PublicKey>& custodian_pubkey = std::nullopt) {
        std::vector<solanatools::transaction::AccountMeta> keys{
            solanatools::transaction::AccountMeta::writable(stake_pubkey, false),
            solanatools::transaction::AccountMeta::read_only(SysVars::clock(), false),
            solanatools::transaction::AccountMeta::read_only(authorized_pubkey, true)
        };
        if (custodian_pubkey.has_value()) {
            keys.push_back(solanatools::transaction::AccountMeta::read_only(*custodian_pubkey, true));
        }
        std::vector<std::uint8_t> data(68U, 0);
        write_u32_le(data, 0, 1U);
        write_bytes(data, 4, new_authorized_pubkey.bytes());
        write_u32_le(data, 36, static_cast<std::uint32_t>(stake_authorize));
        return solanatools::transaction::TransactionInstruction{program_id(), std::move(keys), std::move(data)};
    }

    static solanatools::transaction::TransactionInstruction delegate_stake(
        const solanatools::wallet::PublicKey& stake_pubkey,
        const solanatools::wallet::PublicKey& authorized_pubkey,
        const solanatools::wallet::PublicKey& vote_pubkey) {
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 2U);
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(stake_pubkey, false),
                solanatools::transaction::AccountMeta::read_only(vote_pubkey, false),
                solanatools::transaction::AccountMeta::read_only(SysVars::clock(), false),
                solanatools::transaction::AccountMeta::read_only(SysVars::stake_history(), false),
                solanatools::transaction::AccountMeta::read_only(config_id(), false),
                solanatools::transaction::AccountMeta::read_only(authorized_pubkey, true)
            },
            std::move(data)
        };
    }

    static solanatools::transaction::TransactionInstruction split(
        const solanatools::wallet::PublicKey& stake_pubkey,
        const solanatools::wallet::PublicKey& authorized_pubkey,
        std::uint64_t lamports,
        const solanatools::wallet::PublicKey& split_stake_pubkey) {
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 3U);
        solanatools::core::append_u64_le(data, lamports);
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(stake_pubkey, false),
                solanatools::transaction::AccountMeta::writable(split_stake_pubkey, false),
                solanatools::transaction::AccountMeta::read_only(authorized_pubkey, true)
            },
            std::move(data)
        };
    }

    static solanatools::transaction::TransactionInstruction withdraw(
        const solanatools::wallet::PublicKey& stake_pubkey,
        const solanatools::wallet::PublicKey& withdrawer_pubkey,
        const solanatools::wallet::PublicKey& to_pubkey,
        std::uint64_t lamports,
        const std::optional<solanatools::wallet::PublicKey>& custodian_pubkey = std::nullopt) {
        std::vector<solanatools::transaction::AccountMeta> keys{
            solanatools::transaction::AccountMeta::writable(stake_pubkey, false),
            solanatools::transaction::AccountMeta::writable(to_pubkey, false),
            solanatools::transaction::AccountMeta::read_only(SysVars::clock(), false),
            solanatools::transaction::AccountMeta::read_only(SysVars::stake_history(), false),
            solanatools::transaction::AccountMeta::read_only(withdrawer_pubkey, true)
        };
        if (custodian_pubkey.has_value()) {
            keys.push_back(solanatools::transaction::AccountMeta::read_only(*custodian_pubkey, true));
        }
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 4U);
        solanatools::core::append_u64_le(data, lamports);
        return solanatools::transaction::TransactionInstruction{program_id(), std::move(keys), std::move(data)};
    }

    static solanatools::transaction::TransactionInstruction deactivate(
        const solanatools::wallet::PublicKey& stake_pubkey,
        const solanatools::wallet::PublicKey& authorized_pubkey) {
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 5U);
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(stake_pubkey, false),
                solanatools::transaction::AccountMeta::read_only(SysVars::clock(), false),
                solanatools::transaction::AccountMeta::read_only(authorized_pubkey, true)
            },
            std::move(data)
        };
    }

    static solanatools::transaction::TransactionInstruction set_lockup(
        const solanatools::wallet::PublicKey& stake_pubkey,
        const Lockup& lockup,
        const solanatools::wallet::PublicKey& custodian_pubkey) {
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 6U);
        append_i64_le(data, lockup.unix_timestamp);
        solanatools::core::append_u64_le(data, lockup.epoch);
        solanatools::core::append_bytes(data, lockup_custodian(lockup).bytes());
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(stake_pubkey, false),
                solanatools::transaction::AccountMeta::read_only(custodian_pubkey, true)
            },
            std::move(data)
        };
    }

    static solanatools::transaction::TransactionInstruction merge(
        const solanatools::wallet::PublicKey& destination_stake_pubkey,
        const solanatools::wallet::PublicKey& source_stake_pubkey,
        const solanatools::wallet::PublicKey& authorized_pubkey) {
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 7U);
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(destination_stake_pubkey, false),
                solanatools::transaction::AccountMeta::writable(source_stake_pubkey, false),
                solanatools::transaction::AccountMeta::read_only(SysVars::clock(), false),
                solanatools::transaction::AccountMeta::read_only(SysVars::stake_history(), false),
                solanatools::transaction::AccountMeta::read_only(authorized_pubkey, true)
            },
            std::move(data)
        };
    }

    static solanatools::transaction::TransactionInstruction authorize_with_seed(
        const solanatools::wallet::PublicKey& stake_pubkey,
        const solanatools::wallet::PublicKey& authority_base,
        const std::string& authority_seed,
        const solanatools::wallet::PublicKey& authority_owner,
        const solanatools::wallet::PublicKey& new_authorized_pubkey,
        StakeAuthorize stake_authorize,
        const std::optional<solanatools::wallet::PublicKey>& custodian_pubkey = std::nullopt) {
        std::vector<solanatools::transaction::AccountMeta> keys{
            solanatools::transaction::AccountMeta::writable(stake_pubkey, false),
            solanatools::transaction::AccountMeta::read_only(authority_base, true),
            solanatools::transaction::AccountMeta::read_only(SysVars::clock(), false)
        };
        if (custodian_pubkey.has_value() && custodian_pubkey->to_base58() != authority_base.to_base58()) {
            keys.push_back(solanatools::transaction::AccountMeta::read_only(*custodian_pubkey, true));
        }

        const auto encoded_seed = encode_bincode_string(authority_seed);
        std::vector<std::uint8_t> data(72U + encoded_seed.size(), 0);
        write_u32_le(data, 0, 8U);
        write_bytes(data, 4, new_authorized_pubkey.bytes());
        write_u32_le(data, 36, static_cast<std::uint32_t>(stake_authorize));
        write_bytes(data, 40, encoded_seed);
        write_bytes(data, 40 + encoded_seed.size(), authority_owner.bytes());
        return solanatools::transaction::TransactionInstruction{program_id(), std::move(keys), std::move(data)};
    }

    static solanatools::transaction::TransactionInstruction initialize_checked(
        const solanatools::wallet::PublicKey& stake_pubkey,
        const Authorized& authorized) {
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 9U);
        return solanatools::transaction::TransactionInstruction{
            program_id(),
            {
                solanatools::transaction::AccountMeta::writable(stake_pubkey, false),
                solanatools::transaction::AccountMeta::read_only(SysVars::rent(), false),
                solanatools::transaction::AccountMeta::read_only(authorized.staker, false),
                solanatools::transaction::AccountMeta::read_only(authorized.withdrawer, true)
            },
            std::move(data)
        };
    }

    static solanatools::transaction::TransactionInstruction authorize_checked(
        const solanatools::wallet::PublicKey& stake_pubkey,
        const solanatools::wallet::PublicKey& authorized_pubkey,
        const solanatools::wallet::PublicKey& new_authorized_pubkey,
        StakeAuthorize stake_authorize,
        const std::optional<solanatools::wallet::PublicKey>& custodian_pubkey = std::nullopt) {
        std::vector<solanatools::transaction::AccountMeta> keys{
            solanatools::transaction::AccountMeta::writable(stake_pubkey, false),
            solanatools::transaction::AccountMeta::read_only(SysVars::clock(), false),
            solanatools::transaction::AccountMeta::read_only(authorized_pubkey, true),
            solanatools::transaction::AccountMeta::read_only(new_authorized_pubkey, true)
        };
        if (custodian_pubkey.has_value()) {
            keys.push_back(solanatools::transaction::AccountMeta::read_only(*custodian_pubkey, true));
        }
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 1U);
        solanatools::core::append_u32_le(data, static_cast<std::uint32_t>(stake_authorize));
        return solanatools::transaction::TransactionInstruction{program_id(), std::move(keys), std::move(data)};
    }

    static solanatools::transaction::TransactionInstruction authorize_checked_with_seed(
        const solanatools::wallet::PublicKey& stake_pubkey,
        const solanatools::wallet::PublicKey& authority_base,
        const std::string& authority_seed,
        const solanatools::wallet::PublicKey& authority_owner,
        const solanatools::wallet::PublicKey& new_authorized_pubkey,
        StakeAuthorize stake_authorize,
        const std::optional<solanatools::wallet::PublicKey>& custodian_pubkey = std::nullopt) {
        std::vector<solanatools::transaction::AccountMeta> keys{
            solanatools::transaction::AccountMeta::writable(stake_pubkey, false),
            solanatools::transaction::AccountMeta::read_only(authority_base, true),
            solanatools::transaction::AccountMeta::read_only(SysVars::clock(), false),
            solanatools::transaction::AccountMeta::read_only(new_authorized_pubkey, true)
        };
        if (custodian_pubkey.has_value()) {
            keys.push_back(solanatools::transaction::AccountMeta::read_only(*custodian_pubkey, true));
        }
        const auto encoded_seed = encode_bincode_string(authority_seed);
        std::vector<std::uint8_t> data(40U + encoded_seed.size(), 0);
        write_u32_le(data, 0, 11U);
        write_bytes(data, 4, encoded_seed);
        write_u32_le(data, 4 + encoded_seed.size(), static_cast<std::uint32_t>(stake_authorize));
        write_bytes(data, 8 + encoded_seed.size(), authority_owner.bytes());
        return solanatools::transaction::TransactionInstruction{program_id(), std::move(keys), std::move(data)};
    }

    static solanatools::transaction::TransactionInstruction set_lockup_checked(
        const solanatools::wallet::PublicKey& stake_pubkey,
        const Lockup& lockup,
        const solanatools::wallet::PublicKey& custodian_pubkey) {
        std::vector<solanatools::transaction::AccountMeta> keys{
            solanatools::transaction::AccountMeta::writable(stake_pubkey, false),
            solanatools::transaction::AccountMeta::read_only(custodian_pubkey, true)
        };
        if (lockup.custodian.has_value()) {
            keys.push_back(solanatools::transaction::AccountMeta::read_only(*lockup.custodian, true));
        }
        std::vector<std::uint8_t> data;
        solanatools::core::append_u32_le(data, 6U);
        append_i64_le(data, lockup.unix_timestamp);
        solanatools::core::append_u64_le(data, lockup.epoch);
        return solanatools::transaction::TransactionInstruction{program_id(), std::move(keys), std::move(data)};
    }

    static DecodedInstruction decode(
        const std::vector<std::uint8_t>& data,
        const std::vector<solanatools::wallet::PublicKey>& keys,
        const std::vector<std::uint8_t>& key_indices) {
        DecodedInstruction decoded{program_id(), "Stake Program", "Unknown Instruction", {}, {}};
        if (data.size() < 4U) {
            return decoded;
        }

        const auto instruction = solanatools::core::read_u32_le(data);
        switch (instruction) {
        case 0U:
            decoded.instruction_name = "Initialize";
            break;
        case 1U:
            decoded.instruction_name = data.size() >= 68U ? "Authorize" : "Authorize Checked";
            if (data.size() >= 40U) {
                decoded.values.emplace("Authority Type", stake_authorize_name(static_cast<StakeAuthorize>(solanatools::core::read_u32_le(data, 36))));
            } else if (data.size() >= 8U) {
                decoded.values.emplace("Authority Type", stake_authorize_name(static_cast<StakeAuthorize>(solanatools::core::read_u32_le(data, 4))));
            }
            break;
        case 2U:
            decoded.instruction_name = "Delegate Stake";
            break;
        case 3U:
            decoded.instruction_name = "Split";
            if (data.size() >= 12U) {
                decoded.values.emplace("Lamports", solanatools::core::read_u64_le(data, 4));
            }
            break;
        case 4U:
            decoded.instruction_name = "Withdraw";
            if (data.size() >= 12U) {
                decoded.values.emplace("Lamports", solanatools::core::read_u64_le(data, 4));
            }
            break;
        case 5U:
            decoded.instruction_name = "Deactivate";
            break;
        case 6U:
            decoded.instruction_name = data.size() >= 52U ? "Set Lockup" : "Set Lockup Checked";
            break;
        case 7U:
            decoded.instruction_name = "Merge";
            break;
        case 8U:
            decoded.instruction_name = "Authorize With Seed";
            if (data.size() >= 44U) {
                decoded.values.emplace("Authority Type", stake_authorize_name(static_cast<StakeAuthorize>(solanatools::core::read_u32_le(data, 36))));
            }
            break;
        case 9U:
            decoded.instruction_name = "Initialize Checked";
            break;
        case 11U:
            decoded.instruction_name = "Authorize Checked With Seed";
            if (data.size() >= 28U) {
                const auto seed_length = solanatools::core::read_u64_le(data, 4);
                if (data.size() >= 12U + seed_length + 4U) {
                    decoded.values.emplace("Seed", std::string(data.begin() + 12, data.begin() + 12 + static_cast<std::size_t>(seed_length)));
                    decoded.values.emplace("Authority Type", stake_authorize_name(static_cast<StakeAuthorize>(solanatools::core::read_u32_le(data, 12 + static_cast<std::size_t>(seed_length)))));
                }
            }
            break;
        default:
            break;
        }

        if (key_indices.size() > 0U) {
            decoded.values.emplace("Stake Account", keys[key_indices[0]].to_base58());
        }
        return decoded;
    }

private:
    static std::string stake_authorize_name(StakeAuthorize stake_authorize) {
        switch (stake_authorize) {
        case StakeAuthorize::Staker:
            return "Staker";
        case StakeAuthorize::Withdrawer:
            return "Withdrawer";
        default:
            return "Unknown";
        }
    }

    static solanatools::wallet::PublicKey lockup_custodian(const Lockup& lockup) {
        return lockup.custodian.value_or(solanatools::wallet::PublicKey("11111111111111111111111111111111"));
    }

    static void append_i64_le(std::vector<std::uint8_t>& output, std::int64_t value) {
        solanatools::core::append_u64_le(output, static_cast<std::uint64_t>(value));
    }

    static std::vector<std::uint8_t> encode_bincode_string(const std::string& value) {
        std::vector<std::uint8_t> output;
        solanatools::core::append_u64_le(output, static_cast<std::uint64_t>(value.size()));
        output.insert(output.end(), value.begin(), value.end());
        return output;
    }

    static void write_u32_le(std::vector<std::uint8_t>& output, std::size_t offset, std::uint32_t value) {
        output[offset] = static_cast<std::uint8_t>(value & 0xFFU);
        output[offset + 1] = static_cast<std::uint8_t>((value >> 8U) & 0xFFU);
        output[offset + 2] = static_cast<std::uint8_t>((value >> 16U) & 0xFFU);
        output[offset + 3] = static_cast<std::uint8_t>((value >> 24U) & 0xFFU);
    }

    template <std::size_t N>
    static void write_bytes(std::vector<std::uint8_t>& output, std::size_t offset, const std::array<std::uint8_t, N>& bytes) {
        std::copy(bytes.begin(), bytes.end(), output.begin() + static_cast<std::ptrdiff_t>(offset));
    }

    static void write_bytes(std::vector<std::uint8_t>& output, std::size_t offset, const std::vector<std::uint8_t>& bytes) {
        std::copy(bytes.begin(), bytes.end(), output.begin() + static_cast<std::ptrdiff_t>(offset));
    }
};

} // namespace programs
} // namespace solanatools