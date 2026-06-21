#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "../core/base64.hpp"
#include "types.hpp"
#include "../wallet/public_key.hpp"

namespace solanatools {
namespace rpc {

class RpcClient {
public:
    explicit RpcClient(std::string endpoint);

    [[nodiscard]] const std::string& endpoint() const noexcept;

    [[nodiscard]] RpcResult<nlohmann::json> call(const std::string& method, nlohmann::json params = nlohmann::json::array()) const;
    [[nodiscard]] RpcResult<std::uint64_t> get_balance(const wallet::PublicKey& key) const;
    [[nodiscard]] RpcResult<std::string> get_latest_blockhash() const;
    [[nodiscard]] RpcResult<ContextValue<LatestBlockhashInfo>> get_latest_blockhash_info(
        std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<std::uint64_t> get_first_available_block() const;
    [[nodiscard]] RpcResult<std::string> get_genesis_hash() const;
    [[nodiscard]] RpcResult<std::string> get_health() const;
    [[nodiscard]] RpcResult<SnapshotSlotInfo> get_highest_snapshot_slot() const;
    [[nodiscard]] RpcResult<std::vector<ClusterNode>> get_cluster_nodes() const;
    [[nodiscard]] RpcResult<EpochInfo> get_epoch_info(std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<EpochScheduleInfo> get_epoch_schedule() const;
    [[nodiscard]] RpcResult<LeaderSchedule> get_leader_schedule(
        std::optional<std::uint64_t> slot = std::nullopt,
        std::optional<std::string> identity = std::nullopt,
        std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<NodeIdentity> get_identity() const;
    [[nodiscard]] RpcResult<InflationGovernor> get_inflation_governor(std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<InflationRate> get_inflation_rate() const;
    [[nodiscard]] RpcResult<std::vector<std::optional<InflationReward>>> get_inflation_reward(
        const std::vector<std::string>& addresses,
        std::uint64_t epoch = 0,
        std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<std::uint64_t> get_block_time(std::uint64_t slot) const;
    [[nodiscard]] RpcResult<std::uint64_t> get_block_height(std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<BlockInfo> get_block(
        std::uint64_t slot,
        std::optional<std::string> commitment = std::nullopt,
        const std::string& transaction_details = "full",
        bool block_rewards = false,
        int max_supported_transaction_version = 0) const;
    [[nodiscard]] RpcResult<ContextValue<BlockProductionInfo>> get_block_production(
        std::optional<std::string> identity = std::nullopt,
        std::optional<std::uint64_t> first_slot = std::nullopt,
        std::optional<std::uint64_t> last_slot = std::nullopt,
        std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<ContextValue<std::uint64_t>> get_fee_for_message(
        const std::string& message,
        std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<BlockCommitment> get_block_commitment(std::uint64_t slot) const;
    [[nodiscard]] RpcResult<std::vector<std::uint64_t>> get_blocks(
        std::uint64_t start_slot,
        std::optional<std::uint64_t> end_slot = std::nullopt,
        std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<std::vector<std::uint64_t>> get_blocks_with_limit(
        std::uint64_t start_slot,
        std::uint64_t limit,
        std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<std::uint64_t> get_minimum_balance_for_rent_exemption(
        std::uint64_t account_data_size,
        std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<ContextValue<bool>> is_blockhash_valid(
        const std::string& blockhash,
        std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<std::uint64_t> get_minimum_ledger_slot() const;
    [[nodiscard]] RpcResult<std::uint64_t> get_max_retransmit_slot() const;
    [[nodiscard]] RpcResult<std::uint64_t> get_max_shred_insert_slot() const;
    [[nodiscard]] RpcResult<ContextValue<std::vector<LargeAccount>>> get_largest_accounts(
        std::optional<AccountFilterType> filter = std::nullopt,
        std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<std::vector<PerformanceSample>> get_recent_performance_samples(std::uint64_t limit = 720) const;
    [[nodiscard]] RpcResult<std::uint64_t> get_slot(std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<std::string> get_slot_leader(std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<std::vector<std::string>> get_slot_leaders(
        std::uint64_t start,
        std::uint64_t limit,
        std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<std::vector<ConfirmedSignatureInfo>> get_signatures_for_address(
        const wallet::PublicKey& account,
        std::uint64_t limit = 1000,
        std::optional<std::string> before = std::nullopt,
        std::optional<std::string> until = std::nullopt,
        std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<ContextValue<std::vector<std::optional<SignatureStatusInfo>>>> get_signature_statuses(
        const std::vector<std::string>& transaction_hashes,
        bool search_transaction_history = false) const;
    [[nodiscard]] RpcResult<ContextValue<SupplyInfo>> get_supply(std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<std::string> request_airdrop(
        const wallet::PublicKey& pubkey,
        std::uint64_t lamports,
        std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<TransactionMetaSlotInfo> get_transaction(
        const std::string& signature,
        std::optional<std::string> commitment = std::nullopt,
        int max_supported_transaction_version = 0,
        const std::string& encoding = "json") const;
    [[nodiscard]] RpcResult<std::uint64_t> get_transaction_count(std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<NodeVersion> get_version() const;
    [[nodiscard]] RpcResult<nlohmann::json> get_account_info(const wallet::PublicKey& key) const;
    [[nodiscard]] RpcResult<ContextValue<std::vector<AccountInfo>>> get_multiple_accounts(
        const std::vector<std::string>& accounts,
        std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<std::vector<ProgramAccount>> get_program_accounts(
        const std::string& pubkey,
        std::optional<std::string> commitment = std::nullopt,
        std::optional<std::uint64_t> data_size = std::nullopt,
        std::optional<std::vector<MemCmp>> mem_cmp_list = std::nullopt) const;
    [[nodiscard]] RpcResult<ContextValue<AccountInfo>> get_account_info(
        const wallet::PublicKey& key,
        std::optional<std::string> commitment,
        BinaryEncoding encoding = BinaryEncoding::Base64) const;
    [[nodiscard]] RpcResult<ContextValue<TokenBalance>> get_token_supply(
        const wallet::PublicKey& token_mint,
        std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<ContextValue<TokenBalance>> get_token_account_balance(
        const wallet::PublicKey& key,
        std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<ContextValue<std::vector<TokenAccount>>> get_token_accounts_by_owner(
        const wallet::PublicKey& owner,
        std::optional<wallet::PublicKey> token_mint = std::nullopt,
        std::optional<wallet::PublicKey> token_program_id = std::nullopt,
        std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<ContextValue<std::vector<TokenAccount>>> get_token_accounts_by_delegate(
        const wallet::PublicKey& owner,
        std::optional<wallet::PublicKey> token_mint = std::nullopt,
        std::optional<wallet::PublicKey> token_program_id = std::nullopt,
        std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<ContextValue<TokenAccountInfo>> get_token_account_info(
        const wallet::PublicKey& key,
        std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<ContextValue<TokenMintInfo>> get_token_mint_info(
        const wallet::PublicKey& key,
        std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<ContextValue<std::vector<LargeTokenAccount>>> get_token_largest_accounts(
        const wallet::PublicKey& token_mint,
        std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<VoteAccounts> get_vote_accounts(
        std::optional<std::string> vote_pubkey = std::nullopt,
        std::optional<std::string> commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<ContextValue<SimulationLogs>> simulate_transaction(
        const std::string& transaction,
        bool sig_verify = false,
        std::optional<std::string> commitment = std::nullopt,
        bool replace_recent_blockhash = false,
        std::optional<std::vector<std::string>> accounts_to_return = std::nullopt) const;
    [[nodiscard]] RpcResult<ContextValue<SimulationLogs>> simulate_transaction(
        const std::vector<std::uint8_t>& transaction_bytes,
        bool sig_verify = false,
        std::optional<std::string> commitment = std::nullopt,
        bool replace_recent_blockhash = false,
        std::optional<std::vector<std::string>> accounts_to_return = std::nullopt) const;
    [[nodiscard]] RpcResult<std::string> send_transaction(
        const std::string& transaction,
        bool skip_preflight = false,
        std::optional<std::string> preflight_commitment = std::nullopt) const;
    [[nodiscard]] RpcResult<std::string> send_transaction(
        const std::vector<std::uint8_t>& transaction_bytes,
        bool skip_preflight = false,
        std::optional<std::string> preflight_commitment = std::nullopt) const;

private:
    std::string endpoint_;
};

std::string cluster_url(Cluster cluster);
std::unique_ptr<RpcClient> make_rpc_client(Cluster cluster);
std::unique_ptr<RpcClient> make_rpc_client(std::string endpoint);

nlohmann::json token_account_balance_params(
    const wallet::PublicKey& key,
    std::optional<std::string> commitment = std::nullopt);

nlohmann::json token_accounts_by_owner_params(
    const wallet::PublicKey& owner,
    std::optional<wallet::PublicKey> token_mint = std::nullopt,
    std::optional<wallet::PublicKey> token_program_id = std::nullopt,
    std::optional<std::string> commitment = std::nullopt);

nlohmann::json token_accounts_by_delegate_params(
    const wallet::PublicKey& owner,
    std::optional<wallet::PublicKey> token_mint = std::nullopt,
    std::optional<wallet::PublicKey> token_program_id = std::nullopt,
    std::optional<std::string> commitment = std::nullopt);

nlohmann::json parsed_account_info_params(
    const wallet::PublicKey& key,
    std::optional<std::string> commitment = std::nullopt);

nlohmann::json account_info_params(
    const wallet::PublicKey& key,
    std::optional<std::string> commitment = std::nullopt,
    BinaryEncoding encoding = BinaryEncoding::Base64);

nlohmann::json multiple_accounts_params(
    const std::vector<std::string>& accounts,
    std::optional<std::string> commitment = std::nullopt);

nlohmann::json program_accounts_params(
    const std::string& pubkey,
    std::optional<std::string> commitment = std::nullopt,
    std::optional<std::uint64_t> data_size = std::nullopt,
    std::optional<std::vector<MemCmp>> mem_cmp_list = std::nullopt);

nlohmann::json token_largest_accounts_params(
    const wallet::PublicKey& token_mint,
    std::optional<std::string> commitment = std::nullopt);

nlohmann::json token_supply_params(
    const wallet::PublicKey& token_mint,
    std::optional<std::string> commitment = std::nullopt);

nlohmann::json latest_blockhash_params(std::optional<std::string> commitment = std::nullopt);

nlohmann::json epoch_info_params(std::optional<std::string> commitment = std::nullopt);

nlohmann::json leader_schedule_params(
    std::optional<std::uint64_t> slot = std::nullopt,
    std::optional<std::string> identity = std::nullopt,
    std::optional<std::string> commitment = std::nullopt);

nlohmann::json inflation_governor_params(std::optional<std::string> commitment = std::nullopt);

nlohmann::json inflation_reward_params(
    const std::vector<std::string>& addresses,
    std::uint64_t epoch = 0,
    std::optional<std::string> commitment = std::nullopt);

nlohmann::json block_height_params(std::optional<std::string> commitment = std::nullopt);

nlohmann::json block_params(
    std::uint64_t slot,
    std::optional<std::string> commitment = std::nullopt,
    const std::string& transaction_details = "full",
    bool block_rewards = false,
    int max_supported_transaction_version = 0);

nlohmann::json block_production_params(
    std::optional<std::string> identity = std::nullopt,
    std::optional<std::uint64_t> first_slot = std::nullopt,
    std::optional<std::uint64_t> last_slot = std::nullopt,
    std::optional<std::string> commitment = std::nullopt);

nlohmann::json block_time_params(std::uint64_t slot);

nlohmann::json fee_for_message_params(
    const std::string& message,
    std::optional<std::string> commitment = std::nullopt);

nlohmann::json block_commitment_params(std::uint64_t slot);

nlohmann::json blocks_params(
    std::uint64_t start_slot,
    std::optional<std::uint64_t> end_slot = std::nullopt,
    std::optional<std::string> commitment = std::nullopt);

nlohmann::json blocks_with_limit_params(
    std::uint64_t start_slot,
    std::uint64_t limit,
    std::optional<std::string> commitment = std::nullopt);

nlohmann::json minimum_balance_for_rent_exemption_params(
    std::uint64_t account_data_size,
    std::optional<std::string> commitment = std::nullopt);

nlohmann::json blockhash_valid_params(
    const std::string& blockhash,
    std::optional<std::string> commitment = std::nullopt);

nlohmann::json largest_accounts_params(
    std::optional<AccountFilterType> filter = std::nullopt,
    std::optional<std::string> commitment = std::nullopt);

nlohmann::json recent_performance_samples_params(std::uint64_t limit = 720);

nlohmann::json slot_params(std::optional<std::string> commitment = std::nullopt);

nlohmann::json slot_leaders_params(
    std::uint64_t start,
    std::uint64_t limit,
    std::optional<std::string> commitment = std::nullopt);

nlohmann::json signatures_for_address_params(
    const wallet::PublicKey& account,
    std::uint64_t limit = 1000,
    std::optional<std::string> before = std::nullopt,
    std::optional<std::string> until = std::nullopt,
    std::optional<std::string> commitment = std::nullopt);

nlohmann::json signature_statuses_params(
    const std::vector<std::string>& transaction_hashes,
    bool search_transaction_history = false);

nlohmann::json supply_params(std::optional<std::string> commitment = std::nullopt);

nlohmann::json request_airdrop_params(
    const wallet::PublicKey& pubkey,
    std::uint64_t lamports,
    std::optional<std::string> commitment = std::nullopt);

nlohmann::json vote_accounts_params(
    std::optional<std::string> vote_pubkey = std::nullopt,
    std::optional<std::string> commitment = std::nullopt);

nlohmann::json simulate_transaction_params(
    const std::string& transaction,
    bool sig_verify = false,
    std::optional<std::string> commitment = std::nullopt,
    bool replace_recent_blockhash = false,
    std::optional<std::vector<std::string>> accounts_to_return = std::nullopt);

nlohmann::json send_transaction_params(
    const std::string& transaction,
    bool skip_preflight = false,
    std::optional<std::string> preflight_commitment = std::nullopt);

nlohmann::json transaction_params(
    const std::string& signature,
    std::optional<std::string> commitment = std::nullopt,
    int max_supported_transaction_version = 0,
    const std::string& encoding = "json");

} // namespace rpc
} // namespace solanatools