#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "../wallet/public_key.hpp"

namespace solanatools {
namespace rpc {

enum class BinaryEncoding {
    JsonParsed,
    Base64,
    Base64Zstd
};

enum class Cluster {
    Devnet,
    Testnet,
    Mainnet
};

enum class AccountFilterType {
    Circulating,
    NonCirculating
};

struct RpcError {
    int code{};
    std::string message;
};

template <typename T>
struct ContextValue {
    std::uint64_t slot{};
    T value{};
};

struct TokenBalance {
    std::string amount;
    int decimals{};
    std::optional<double> ui_amount;
    std::string ui_amount_string;
};

struct TokenAccountParsedInfo {
    bool is_native{false};
    wallet::PublicKey mint;
    wallet::PublicKey owner;
    std::optional<wallet::PublicKey> delegate;
    std::optional<TokenBalance> delegated_amount;
    std::string state;
    TokenBalance token_amount;
};

struct TokenAccountParsedData {
    TokenAccountParsedInfo info;
    std::string type;
};

struct TokenAccountData {
    std::string program;
    std::uint64_t space{};
    TokenAccountParsedData parsed;
};

struct TokenAccountInfo {
    TokenAccountData data;
    bool executable{false};
    std::uint64_t lamports{};
    wallet::PublicKey owner;
    std::uint64_t rent_epoch{};
};

struct TokenAccount {
    TokenAccountInfo account;
    wallet::PublicKey public_key;
};

struct TokenMintParsedInfo {
    std::optional<wallet::PublicKey> freeze_authority;
    std::optional<wallet::PublicKey> mint_authority;
    std::uint8_t decimals{};
    bool is_initialized{false};
    std::string supply;
};

struct TokenMintParsedData {
    TokenMintParsedInfo info;
    std::string type;
};

struct TokenMintData {
    std::string program;
    std::uint64_t space{};
    TokenMintParsedData parsed;
};

struct TokenMintInfo {
    TokenMintData data;
    bool executable{false};
    std::uint64_t lamports{};
    wallet::PublicKey owner;
    std::uint64_t rent_epoch{};
};

struct LargeTokenAccount : TokenBalance {
    wallet::PublicKey address;
};

struct BlockCommitment {
    std::optional<std::vector<std::uint64_t>> commitment;
    std::uint64_t total_stake{};
};

struct SlotRange {
    std::uint64_t first_slot{};
    std::uint64_t last_slot{};
};

struct BlockProductionInfo {
    std::map<std::string, std::vector<std::uint64_t>> by_identity;
    SlotRange range;
};

struct LatestBlockhashInfo {
    std::string blockhash;
    std::uint64_t last_valid_block_height{};
};

struct NodeIdentity {
    std::string identity;
};

struct ClusterNode {
    std::uint64_t feature_set{};
    std::string gossip;
    std::string public_key;
    std::optional<std::string> rpc;
    std::uint64_t shred_version{};
    std::string tpu;
    std::string version;
};

struct NodeVersion {
    std::uint64_t feature_set{};
    std::string solana_core;
};

struct EpochInfo {
    std::uint64_t absolute_slot{};
    std::uint64_t block_height{};
    std::uint64_t epoch{};
    std::uint64_t slot_index{};
    std::uint64_t slots_in_epoch{};
};

struct EpochScheduleInfo {
    std::uint64_t first_normal_epoch{};
    std::uint64_t first_normal_slot{};
    std::uint64_t leader_schedule_slot_offset{};
    std::uint64_t slots_per_epoch{};
    bool warmup{false};
};

using LeaderSchedule = std::map<std::string, std::vector<std::uint64_t>>;

struct InflationRate {
    std::uint64_t epoch{};
    double foundation{};
    double total{};
    double validator{};
};

struct InflationGovernor {
    double initial{};
    double terminal{};
    double taper{};
    double foundation{};
    std::uint64_t foundation_term{};
};

struct InflationReward {
    std::uint64_t epoch{};
    std::uint64_t effective_slot{};
    std::uint64_t amount{};
    std::uint64_t post_balance{};
};

struct SnapshotSlotInfo {
    std::uint64_t full{};
    std::optional<std::uint64_t> incremental;
};

struct PerformanceSample {
    std::uint64_t num_slots{};
    std::uint64_t num_transactions{};
    std::uint64_t sample_period_secs{};
    std::uint64_t slot{};
};

struct SignatureStatusInfo {
    std::uint64_t slot{};
    std::optional<std::uint64_t> confirmations;
    nlohmann::json err;
    nlohmann::json status;
    std::string confirmation_status;
};

struct ConfirmedSignatureInfo {
    std::optional<std::uint64_t> block_time;
    std::string confirmation_status;
    nlohmann::json err;
    std::optional<std::string> memo;
    std::string signature;
    std::uint64_t slot{};
};

struct TransactionInstructionInfo {
    std::vector<std::uint64_t> accounts;
    std::string data;
    std::uint64_t program_id_index{};
};

struct InnerInstructionInfo {
    std::uint64_t index{};
    std::vector<TransactionInstructionInfo> instructions;
};

struct TransactionMessageHeaderInfo {
    std::uint64_t num_readonly_signed_accounts{};
    std::uint64_t num_readonly_unsigned_accounts{};
    std::uint64_t num_required_signatures{};
};

struct TransactionMessageInfo {
    std::vector<std::string> account_keys;
    TransactionMessageHeaderInfo header;
    std::vector<TransactionInstructionInfo> instructions;
    std::string recent_blockhash;
};

struct TransactionInfo {
    TransactionMessageInfo message;
    std::vector<std::string> signatures;
};

struct TransactionMetaInfo {
    nlohmann::json error;
    std::uint64_t fee{};
    std::vector<InnerInstructionInfo> inner_instructions;
    std::vector<std::string> log_messages;
    std::vector<std::uint64_t> post_balances;
    nlohmann::json post_token_balances;
    std::vector<std::uint64_t> pre_balances;
    nlohmann::json pre_token_balances;
    nlohmann::json rewards;
    nlohmann::json status;
};

struct BlockTransactionInfo {
    TransactionMetaInfo meta;
    TransactionInfo transaction;
};

struct RewardInfo {
    std::string pubkey;
    std::int64_t lamports{};
    std::uint64_t post_balance{};
    std::string reward_type;
};

struct BlockInfo {
    std::uint64_t block_time{};
    std::string blockhash;
    std::string previous_blockhash;
    std::uint64_t parent_slot{};
    std::optional<std::uint64_t> block_height;
    std::vector<RewardInfo> rewards;
    std::vector<BlockTransactionInfo> transactions;
};

struct TransactionMetaSlotInfo {
    std::optional<std::uint64_t> block_time;
    TransactionMetaInfo meta;
    std::uint64_t slot{};
    TransactionInfo transaction;
};

struct LargeAccount {
    std::string address;
    std::uint64_t lamports{};
};

struct SupplyInfo {
    std::uint64_t circulating{};
    std::uint64_t non_circulating{};
    std::vector<std::string> non_circulating_accounts;
    std::uint64_t total{};
};

struct AccountInfo {
    nlohmann::json data;
    bool executable{false};
    std::uint64_t lamports{};
    wallet::PublicKey owner;
    std::uint64_t rent_epoch{};
};

struct SimulationLogs {
    std::vector<AccountInfo> accounts;
    nlohmann::json error;
    std::vector<std::string> logs;
    std::optional<std::uint64_t> units_consumed;
};

struct VoteAccount {
    std::uint64_t root_slot{};
    std::string vote_public_key;
    std::string node_public_key;
    std::uint64_t activated_stake{};
    bool epoch_vote_account{false};
    std::uint64_t commission{};
    std::uint64_t last_vote{};
    std::vector<std::array<std::uint64_t, 3>> epoch_credits;
};

struct VoteAccounts {
    std::vector<VoteAccount> current;
    std::vector<VoteAccount> delinquent;
};

struct ProgramAccount {
    AccountInfo account;
    std::string public_key;
};

struct MemCmp {
    std::uint64_t offset{};
    std::string bytes;
};

template <typename T>
struct RpcResult {
    bool success{false};
    T value{};
    std::optional<RpcError> error;
    nlohmann::json raw;
};

} // namespace rpc
} // namespace solanatools