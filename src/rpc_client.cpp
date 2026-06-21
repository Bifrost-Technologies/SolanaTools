#include "../include/solanatools/rpc/rpc_client.hpp"

#include <stdexcept>

#include <cpr/cpr.h>

namespace solanatools {
namespace rpc {
namespace {

std::string encoding_name(BinaryEncoding encoding) {
    switch (encoding) {
    case BinaryEncoding::JsonParsed:
        return "jsonParsed";
    case BinaryEncoding::Base64Zstd:
        return "base64+zstd";
    case BinaryEncoding::Base64:
    default:
        return "base64";
    }
}

LatestBlockhashInfo parse_latest_blockhash_info(const nlohmann::json& value) {
    LatestBlockhashInfo info;
    info.blockhash = value.at("blockhash").get<std::string>();
    info.last_valid_block_height = value.at("lastValidBlockHeight").get<std::uint64_t>();
    return info;
}

TokenBalance parse_token_balance(const nlohmann::json& value) {
    TokenBalance balance;
    balance.amount = value.at("amount").get<std::string>();
    balance.decimals = value.at("decimals").get<int>();
    if (value.contains("uiAmount") && !value.at("uiAmount").is_null()) {
        balance.ui_amount = value.at("uiAmount").get<double>();
    }
    balance.ui_amount_string = value.at("uiAmountString").get<std::string>();
    return balance;
}

VoteAccount parse_vote_account(const nlohmann::json& value) {
    VoteAccount account;
    account.root_slot = value.at("rootSlot").get<std::uint64_t>();
    account.vote_public_key = value.at("votePubkey").get<std::string>();
    account.node_public_key = value.at("nodePubkey").get<std::string>();
    account.activated_stake = value.at("activatedStake").get<std::uint64_t>();
    account.epoch_vote_account = value.at("epochVoteAccount").get<bool>();
    account.commission = value.at("commission").get<std::uint64_t>();
    account.last_vote = value.at("lastVote").get<std::uint64_t>();
    const auto& epoch_credits = value.at("epochCredits");
    account.epoch_credits.reserve(epoch_credits.size());
    for (const auto& item : epoch_credits) {
        account.epoch_credits.push_back(std::array<std::uint64_t, 3>{
            item.at(0).get<std::uint64_t>(),
            item.at(1).get<std::uint64_t>(),
            item.at(2).get<std::uint64_t>()
        });
    }
    return account;
}

TokenAccount parse_token_account(const nlohmann::json& value) {
    TokenAccount account;
    const auto& account_json = value.at("account");
    const auto& data_json = account_json.at("data");
    const auto& parsed_json = data_json.at("parsed");
    const auto& info_json = parsed_json.at("info");

    account.public_key = wallet::PublicKey(value.at("pubkey").get<std::string>());
    account.account.executable = account_json.at("executable").get<bool>();
    account.account.lamports = account_json.at("lamports").get<std::uint64_t>();
    account.account.owner = wallet::PublicKey(account_json.at("owner").get<std::string>());
    account.account.rent_epoch = account_json.at("rentEpoch").get<std::uint64_t>();
    account.account.data.program = data_json.at("program").get<std::string>();
    account.account.data.space = data_json.at("space").get<std::uint64_t>();
    account.account.data.parsed.type = parsed_json.at("type").get<std::string>();
    account.account.data.parsed.info.is_native = info_json.value("isNative", false);
    account.account.data.parsed.info.mint = wallet::PublicKey(info_json.at("mint").get<std::string>());
    account.account.data.parsed.info.owner = wallet::PublicKey(info_json.at("owner").get<std::string>());
    if (info_json.contains("delegate") && !info_json.at("delegate").is_null()) {
        account.account.data.parsed.info.delegate = wallet::PublicKey(info_json.at("delegate").get<std::string>());
    }
    if (info_json.contains("delegatedAmount") && !info_json.at("delegatedAmount").is_null()) {
        account.account.data.parsed.info.delegated_amount = parse_token_balance(info_json.at("delegatedAmount"));
    }
    account.account.data.parsed.info.state = info_json.at("state").get<std::string>();
    account.account.data.parsed.info.token_amount = parse_token_balance(info_json.at("tokenAmount"));
    return account;
}

TokenAccountInfo parse_token_account_info(const nlohmann::json& value) {
    TokenAccountInfo info;
    const auto& parsed = parse_token_account(nlohmann::json{{"account", value}, {"pubkey", "11111111111111111111111111111111"}});
    info = parsed.account;
    return info;
}

TokenMintInfo parse_token_mint_info(const nlohmann::json& value) {
    TokenMintInfo info;
    const auto& data_json = value.at("data");
    const auto& parsed_json = data_json.at("parsed");
    const auto& info_json = parsed_json.at("info");

    info.executable = value.at("executable").get<bool>();
    info.lamports = value.at("lamports").get<std::uint64_t>();
    info.owner = wallet::PublicKey(value.at("owner").get<std::string>());
    info.rent_epoch = value.at("rentEpoch").get<std::uint64_t>();
    info.data.program = data_json.at("program").get<std::string>();
    info.data.space = data_json.at("space").get<std::uint64_t>();
    info.data.parsed.type = parsed_json.at("type").get<std::string>();
    if (info_json.contains("freezeAuthority") && !info_json.at("freezeAuthority").is_null()) {
        info.data.parsed.info.freeze_authority = wallet::PublicKey(info_json.at("freezeAuthority").get<std::string>());
    }
    if (info_json.contains("mintAuthority") && !info_json.at("mintAuthority").is_null()) {
        info.data.parsed.info.mint_authority = wallet::PublicKey(info_json.at("mintAuthority").get<std::string>());
    }
    info.data.parsed.info.decimals = info_json.at("decimals").get<std::uint8_t>();
    info.data.parsed.info.is_initialized = info_json.at("isInitialized").get<bool>();
    info.data.parsed.info.supply = info_json.at("supply").get<std::string>();
    return info;
}

LargeTokenAccount parse_large_token_account(const nlohmann::json& value) {
    LargeTokenAccount account;
    account.address = wallet::PublicKey(value.at("address").get<std::string>());
    account.amount = value.at("amount").get<std::string>();
    account.decimals = value.at("decimals").get<int>();
    if (value.contains("uiAmount") && !value.at("uiAmount").is_null()) {
        account.ui_amount = value.at("uiAmount").get<double>();
    }
    account.ui_amount_string = value.at("uiAmountString").get<std::string>();
    return account;
}

BlockCommitment parse_block_commitment(const nlohmann::json& value) {
    BlockCommitment commitment;
    if (value.contains("commitment") && !value.at("commitment").is_null()) {
        commitment.commitment = value.at("commitment").get<std::vector<std::uint64_t>>();
    }
    commitment.total_stake = value.at("totalStake").get<std::uint64_t>();
    return commitment;
}

BlockProductionInfo parse_block_production_info(const nlohmann::json& value) {
    BlockProductionInfo info;
    info.by_identity = value.at("byIdentity").get<std::map<std::string, std::vector<std::uint64_t>>>();
    info.range.first_slot = value.at("range").at("firstSlot").get<std::uint64_t>();
    info.range.last_slot = value.at("range").at("lastSlot").get<std::uint64_t>();
    return info;
}

NodeIdentity parse_node_identity(const nlohmann::json& value) {
    NodeIdentity identity;
    identity.identity = value.at("identity").get<std::string>();
    return identity;
}

ClusterNode parse_cluster_node(const nlohmann::json& value) {
    ClusterNode node;
    node.feature_set = value.at("featureSet").get<std::uint64_t>();
    node.gossip = value.at("gossip").get<std::string>();
    node.public_key = value.at("pubkey").get<std::string>();
    if (value.contains("rpc") && !value.at("rpc").is_null()) {
        node.rpc = value.at("rpc").get<std::string>();
    }
    node.shred_version = value.at("shredVersion").get<std::uint64_t>();
    node.tpu = value.at("tpu").get<std::string>();
    node.version = value.at("version").get<std::string>();
    return node;
}

NodeVersion parse_node_version(const nlohmann::json& value) {
    NodeVersion version;
    version.feature_set = value.at("feature-set").get<std::uint64_t>();
    version.solana_core = value.at("solana-core").get<std::string>();
    return version;
}

EpochInfo parse_epoch_info(const nlohmann::json& value) {
    EpochInfo info;
    info.absolute_slot = value.at("absoluteSlot").get<std::uint64_t>();
    info.block_height = value.at("blockHeight").get<std::uint64_t>();
    info.epoch = value.at("epoch").get<std::uint64_t>();
    info.slot_index = value.at("slotIndex").get<std::uint64_t>();
    info.slots_in_epoch = value.at("slotsInEpoch").get<std::uint64_t>();
    return info;
}

EpochScheduleInfo parse_epoch_schedule_info(const nlohmann::json& value) {
    EpochScheduleInfo info;
    info.first_normal_epoch = value.at("firstNormalEpoch").get<std::uint64_t>();
    info.first_normal_slot = value.at("firstNormalSlot").get<std::uint64_t>();
    info.leader_schedule_slot_offset = value.at("leaderScheduleSlotOffset").get<std::uint64_t>();
    info.slots_per_epoch = value.at("slotsPerEpoch").get<std::uint64_t>();
    info.warmup = value.at("warmup").get<bool>();
    return info;
}

InflationRate parse_inflation_rate(const nlohmann::json& value) {
    InflationRate rate;
    rate.epoch = value.at("epoch").get<std::uint64_t>();
    rate.foundation = value.at("foundation").get<double>();
    rate.total = value.at("total").get<double>();
    rate.validator = value.at("validator").get<double>();
    return rate;
}

InflationGovernor parse_inflation_governor(const nlohmann::json& value) {
    InflationGovernor governor;
    governor.initial = value.at("initial").get<double>();
    governor.terminal = value.at("terminal").get<double>();
    governor.taper = value.at("taper").get<double>();
    governor.foundation = value.at("foundation").get<double>();
    governor.foundation_term = value.at("foundationTerm").get<std::uint64_t>();
    return governor;
}

std::optional<InflationReward> parse_inflation_reward(const nlohmann::json& value) {
    if (value.is_null()) {
        return std::nullopt;
    }

    InflationReward reward;
    reward.amount = value.at("amount").get<std::uint64_t>();
    reward.effective_slot = value.at("effectiveSlot").get<std::uint64_t>();
    reward.epoch = value.at("epoch").get<std::uint64_t>();
    reward.post_balance = value.at("postBalance").get<std::uint64_t>();
    return reward;
}

SnapshotSlotInfo parse_snapshot_slot_info(const nlohmann::json& value) {
    SnapshotSlotInfo info;
    info.full = value.at("full").get<std::uint64_t>();
    if (value.contains("incremental") && !value.at("incremental").is_null()) {
        info.incremental = value.at("incremental").get<std::uint64_t>();
    }
    return info;
}

PerformanceSample parse_performance_sample(const nlohmann::json& value) {
    PerformanceSample sample;
    sample.num_slots = value.at("numSlots").get<std::uint64_t>();
    sample.num_transactions = value.at("numTransactions").get<std::uint64_t>();
    sample.sample_period_secs = value.at("samplePeriodSecs").get<std::uint64_t>();
    sample.slot = value.at("slot").get<std::uint64_t>();
    return sample;
}

std::optional<SignatureStatusInfo> parse_signature_status_info(const nlohmann::json& value) {
    if (value.is_null()) {
        return std::nullopt;
    }

    SignatureStatusInfo info;
    info.slot = value.at("slot").get<std::uint64_t>();
    if (value.contains("confirmations") && !value.at("confirmations").is_null()) {
        info.confirmations = value.at("confirmations").get<std::uint64_t>();
    }
    info.err = value.at("err");
    info.status = value.at("status");
    info.confirmation_status = value.at("confirmationStatus").get<std::string>();
    return info;
}

ConfirmedSignatureInfo parse_confirmed_signature_info(const nlohmann::json& value) {
    ConfirmedSignatureInfo info;
    if (value.contains("blockTime") && !value.at("blockTime").is_null()) {
        info.block_time = value.at("blockTime").get<std::uint64_t>();
    }
    if (value.contains("confirmationStatus") && !value.at("confirmationStatus").is_null()) {
        info.confirmation_status = value.at("confirmationStatus").get<std::string>();
    }
    info.err = value.at("err");
    if (value.contains("memo") && !value.at("memo").is_null()) {
        info.memo = value.at("memo").get<std::string>();
    }
    info.signature = value.at("signature").get<std::string>();
    info.slot = value.at("slot").get<std::uint64_t>();
    return info;
}

TransactionInstructionInfo parse_transaction_instruction_info(const nlohmann::json& value) {
    TransactionInstructionInfo info;
    info.accounts = value.at("accounts").get<std::vector<std::uint64_t>>();
    info.data = value.at("data").get<std::string>();
    info.program_id_index = value.at("programIdIndex").get<std::uint64_t>();
    return info;
}

InnerInstructionInfo parse_inner_instruction_info(const nlohmann::json& value) {
    InnerInstructionInfo info;
    info.index = value.at("index").get<std::uint64_t>();
    const auto& instructions = value.at("instructions");
    info.instructions.reserve(instructions.size());
    for (const auto& item : instructions) {
        info.instructions.push_back(parse_transaction_instruction_info(item));
    }
    return info;
}

TransactionMetaSlotInfo parse_transaction_meta_slot_info(const nlohmann::json& value) {
    TransactionMetaSlotInfo info;
    if (value.contains("blockTime") && !value.at("blockTime").is_null()) {
        info.block_time = value.at("blockTime").get<std::uint64_t>();
    }

    const auto& meta = value.at("meta");
    info.meta.error = meta.at("err");
    info.meta.fee = meta.at("fee").get<std::uint64_t>();
    const auto& inner_instructions = meta.at("innerInstructions");
    info.meta.inner_instructions.reserve(inner_instructions.size());
    for (const auto& item : inner_instructions) {
        info.meta.inner_instructions.push_back(parse_inner_instruction_info(item));
    }
    info.meta.log_messages = meta.at("logMessages").get<std::vector<std::string>>();
    info.meta.post_balances = meta.at("postBalances").get<std::vector<std::uint64_t>>();
    info.meta.post_token_balances = meta.at("postTokenBalances");
    info.meta.pre_balances = meta.at("preBalances").get<std::vector<std::uint64_t>>();
    info.meta.pre_token_balances = meta.at("preTokenBalances");
    info.meta.rewards = meta.at("rewards");
    info.meta.status = meta.at("status");

    info.slot = value.at("slot").get<std::uint64_t>();

    const auto& transaction = value.at("transaction");
    info.transaction.signatures = transaction.at("signatures").get<std::vector<std::string>>();
    const auto& message = transaction.at("message");
    info.transaction.message.account_keys = message.at("accountKeys").get<std::vector<std::string>>();
    const auto& header = message.at("header");
    info.transaction.message.header.num_readonly_signed_accounts = header.at("numReadonlySignedAccounts").get<std::uint64_t>();
    info.transaction.message.header.num_readonly_unsigned_accounts = header.at("numReadonlyUnsignedAccounts").get<std::uint64_t>();
    info.transaction.message.header.num_required_signatures = header.at("numRequiredSignatures").get<std::uint64_t>();
    const auto& instructions = message.at("instructions");
    info.transaction.message.instructions.reserve(instructions.size());
    for (const auto& item : instructions) {
        info.transaction.message.instructions.push_back(parse_transaction_instruction_info(item));
    }
    info.transaction.message.recent_blockhash = message.at("recentBlockhash").get<std::string>();
    return info;
}

TransactionMetaInfo parse_transaction_meta_info(const nlohmann::json& meta) {
    TransactionMetaInfo info;
    info.error = meta.at("err");
    info.fee = meta.at("fee").get<std::uint64_t>();
    const auto& inner_instructions = meta.at("innerInstructions");
    info.inner_instructions.reserve(inner_instructions.size());
    for (const auto& item : inner_instructions) {
        info.inner_instructions.push_back(parse_inner_instruction_info(item));
    }
    info.log_messages = meta.at("logMessages").get<std::vector<std::string>>();
    info.post_balances = meta.at("postBalances").get<std::vector<std::uint64_t>>();
    info.post_token_balances = meta.at("postTokenBalances");
    info.pre_balances = meta.at("preBalances").get<std::vector<std::uint64_t>>();
    info.pre_token_balances = meta.at("preTokenBalances");
    info.rewards = meta.at("rewards");
    info.status = meta.at("status");
    return info;
}

TransactionInfo parse_transaction_info(const nlohmann::json& transaction) {
    TransactionInfo info;
    info.signatures = transaction.at("signatures").get<std::vector<std::string>>();
    const auto& message = transaction.at("message");
    info.message.account_keys = message.at("accountKeys").get<std::vector<std::string>>();
    const auto& header = message.at("header");
    info.message.header.num_readonly_signed_accounts = header.at("numReadonlySignedAccounts").get<std::uint64_t>();
    info.message.header.num_readonly_unsigned_accounts = header.at("numReadonlyUnsignedAccounts").get<std::uint64_t>();
    info.message.header.num_required_signatures = header.at("numRequiredSignatures").get<std::uint64_t>();
    const auto& instructions = message.at("instructions");
    info.message.instructions.reserve(instructions.size());
    for (const auto& item : instructions) {
        info.message.instructions.push_back(parse_transaction_instruction_info(item));
    }
    info.message.recent_blockhash = message.at("recentBlockhash").get<std::string>();
    return info;
}

RewardInfo parse_reward_info(const nlohmann::json& value) {
    RewardInfo info;
    info.pubkey = value.at("pubkey").get<std::string>();
    info.lamports = value.at("lamports").get<std::int64_t>();
    info.post_balance = value.at("postBalance").get<std::uint64_t>();
    info.reward_type = value.at("rewardType").get<std::string>();
    return info;
}

BlockTransactionInfo parse_block_transaction_info(const nlohmann::json& value) {
    BlockTransactionInfo info;
    info.meta = parse_transaction_meta_info(value.at("meta"));
    info.transaction = parse_transaction_info(value.at("transaction"));
    return info;
}

BlockInfo parse_block_info(const nlohmann::json& value) {
    BlockInfo info;
    info.block_time = value.at("blockTime").get<std::uint64_t>();
    info.blockhash = value.at("blockhash").get<std::string>();
    info.previous_blockhash = value.at("previousBlockhash").get<std::string>();
    info.parent_slot = value.at("parentSlot").get<std::uint64_t>();
    if (value.contains("blockHeight") && !value.at("blockHeight").is_null()) {
        info.block_height = value.at("blockHeight").get<std::uint64_t>();
    }
    const auto& rewards = value.at("rewards");
    info.rewards.reserve(rewards.size());
    for (const auto& item : rewards) {
        info.rewards.push_back(parse_reward_info(item));
    }
    const auto& transactions = value.at("transactions");
    info.transactions.reserve(transactions.size());
    for (const auto& item : transactions) {
        info.transactions.push_back(parse_block_transaction_info(item));
    }
    return info;
}

LargeAccount parse_large_account(const nlohmann::json& value) {
    LargeAccount account;
    account.address = value.at("address").get<std::string>();
    account.lamports = value.at("lamports").get<std::uint64_t>();
    return account;
}

SupplyInfo parse_supply_info(const nlohmann::json& value) {
    SupplyInfo info;
    info.circulating = value.at("circulating").get<std::uint64_t>();
    info.non_circulating = value.at("nonCirculating").get<std::uint64_t>();
    info.non_circulating_accounts = value.at("nonCirculatingAccounts").get<std::vector<std::string>>();
    info.total = value.at("total").get<std::uint64_t>();
    return info;
}

std::string account_filter_name(AccountFilterType filter) {
    switch (filter) {
    case AccountFilterType::NonCirculating:
        return "nonCirculating";
    case AccountFilterType::Circulating:
    default:
        return "circulating";
    }
}

AccountInfo parse_account_info(const nlohmann::json& value) {
    AccountInfo info;
    info.data = value.at("data");
    info.executable = value.at("executable").get<bool>();
    info.lamports = value.at("lamports").get<std::uint64_t>();
    info.owner = wallet::PublicKey(value.at("owner").get<std::string>());
    info.rent_epoch = value.at("rentEpoch").get<std::uint64_t>();
    return info;
}

SimulationLogs parse_simulation_logs(const nlohmann::json& value) {
    SimulationLogs info;
    if (value.contains("accounts") && !value.at("accounts").is_null()) {
        const auto& accounts = value.at("accounts");
        info.accounts.reserve(accounts.size());
        for (const auto& item : accounts) {
            info.accounts.push_back(parse_account_info(item));
        }
    }
    info.error = value.at("err");
    if (value.contains("logs") && !value.at("logs").is_null()) {
        info.logs = value.at("logs").get<std::vector<std::string>>();
    }
    if (value.contains("unitsConsumed") && !value.at("unitsConsumed").is_null()) {
        info.units_consumed = value.at("unitsConsumed").get<std::uint64_t>();
    }
    return info;
}

} // namespace

RpcClient::RpcClient(std::string endpoint)
    : endpoint_(std::move(endpoint)) {
}

const std::string& RpcClient::endpoint() const noexcept {
    return endpoint_;
}

RpcResult<nlohmann::json> RpcClient::call(const std::string& method, nlohmann::json params) const {
    nlohmann::json payload = {
        {"jsonrpc", "2.0"},
        {"id", 1},
        {"method", method},
        {"params", std::move(params)}
    };

    const auto response = cpr::Post(
        cpr::Url{endpoint_},
        cpr::Header{{"Content-Type", "application/json"}},
        cpr::Body{payload.dump()});

    RpcResult<nlohmann::json> result;
    if (response.error.code != cpr::ErrorCode::OK) {
        result.error = RpcError{static_cast<int>(response.error.code), response.error.message};
        return result;
    }

    result.raw = nlohmann::json::parse(response.text);
    if (result.raw.contains("error")) {
        result.error = RpcError{
            result.raw["error"].value("code", -1),
            result.raw["error"].value("message", std::string{"unknown rpc error"})
        };
        return result;
    }

    result.success = true;
    result.value = result.raw.at("result");
    return result;
}

RpcResult<std::uint64_t> RpcClient::get_balance(const wallet::PublicKey& key) const {
    const auto rpc = call("getBalance", nlohmann::json::array({key.to_base58()}));
    RpcResult<std::uint64_t> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = rpc.value.at("value").get<std::uint64_t>();
    }
    return result;
}

RpcResult<std::string> RpcClient::get_latest_blockhash() const {
    const auto rpc = call("getLatestBlockhash");
    RpcResult<std::string> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = rpc.value.at("value").at("blockhash").get<std::string>();
    }
    return result;
}

RpcResult<ContextValue<LatestBlockhashInfo>> RpcClient::get_latest_blockhash_info(std::optional<std::string> commitment) const {
    const auto rpc = call("getLatestBlockhash", latest_blockhash_params(std::move(commitment)));
    RpcResult<ContextValue<LatestBlockhashInfo>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value.slot = rpc.value.at("context").at("slot").get<std::uint64_t>();
        result.value.value = parse_latest_blockhash_info(rpc.value.at("value"));
    }
    return result;
}

RpcResult<std::uint64_t> RpcClient::get_first_available_block() const {
    const auto rpc = call("getFirstAvailableBlock");
    RpcResult<std::uint64_t> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = rpc.value.get<std::uint64_t>();
    }
    return result;
}

RpcResult<std::string> RpcClient::get_genesis_hash() const {
    const auto rpc = call("getGenesisHash");
    RpcResult<std::string> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = rpc.value.get<std::string>();
    }
    return result;
}

RpcResult<std::string> RpcClient::get_health() const {
    const auto rpc = call("getHealth");
    RpcResult<std::string> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = rpc.value.get<std::string>();
    }
    return result;
}

RpcResult<SnapshotSlotInfo> RpcClient::get_highest_snapshot_slot() const {
    const auto rpc = call("getHighestSnapshotSlot");
    RpcResult<SnapshotSlotInfo> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = parse_snapshot_slot_info(rpc.value);
    }
    return result;
}

RpcResult<std::vector<ClusterNode>> RpcClient::get_cluster_nodes() const {
    const auto rpc = call("getClusterNodes");
    RpcResult<std::vector<ClusterNode>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value.reserve(rpc.value.size());
        for (const auto& item : rpc.value) {
            result.value.push_back(parse_cluster_node(item));
        }
    }
    return result;
}

RpcResult<EpochInfo> RpcClient::get_epoch_info(std::optional<std::string> commitment) const {
    const auto rpc = call("getEpochInfo", epoch_info_params(std::move(commitment)));
    RpcResult<EpochInfo> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = parse_epoch_info(rpc.value);
    }
    return result;
}

RpcResult<EpochScheduleInfo> RpcClient::get_epoch_schedule() const {
    const auto rpc = call("getEpochSchedule");
    RpcResult<EpochScheduleInfo> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = parse_epoch_schedule_info(rpc.value);
    }
    return result;
}

RpcResult<LeaderSchedule> RpcClient::get_leader_schedule(
    std::optional<std::uint64_t> slot,
    std::optional<std::string> identity,
    std::optional<std::string> commitment) const {
    const auto rpc = call("getLeaderSchedule", leader_schedule_params(slot, std::move(identity), std::move(commitment)));
    RpcResult<LeaderSchedule> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = rpc.value.get<LeaderSchedule>();
    }
    return result;
}

RpcResult<NodeIdentity> RpcClient::get_identity() const {
    const auto rpc = call("getIdentity");
    RpcResult<NodeIdentity> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = parse_node_identity(rpc.value);
    }
    return result;
}

RpcResult<InflationGovernor> RpcClient::get_inflation_governor(std::optional<std::string> commitment) const {
    const auto rpc = call("getInflationGovernor", inflation_governor_params(std::move(commitment)));
    RpcResult<InflationGovernor> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = parse_inflation_governor(rpc.value);
    }
    return result;
}

RpcResult<InflationRate> RpcClient::get_inflation_rate() const {
    const auto rpc = call("getInflationRate");
    RpcResult<InflationRate> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = parse_inflation_rate(rpc.value);
    }
    return result;
}

RpcResult<std::vector<std::optional<InflationReward>>> RpcClient::get_inflation_reward(
    const std::vector<std::string>& addresses,
    std::uint64_t epoch,
    std::optional<std::string> commitment) const {
    const auto rpc = call("getInflationReward", inflation_reward_params(addresses, epoch, std::move(commitment)));
    RpcResult<std::vector<std::optional<InflationReward>>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value.reserve(rpc.value.size());
        for (const auto& item : rpc.value) {
            result.value.push_back(parse_inflation_reward(item));
        }
    }
    return result;
}

RpcResult<std::uint64_t> RpcClient::get_block_time(std::uint64_t slot) const {
    const auto rpc = call("getBlockTime", block_time_params(slot));
    RpcResult<std::uint64_t> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = rpc.value.get<std::uint64_t>();
    }
    return result;
}

RpcResult<ContextValue<std::uint64_t>> RpcClient::get_fee_for_message(
    const std::string& message,
    std::optional<std::string> commitment) const {
    const auto rpc = call("getFeeForMessage", fee_for_message_params(message, std::move(commitment)));
    RpcResult<ContextValue<std::uint64_t>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value.slot = rpc.value.at("context").at("slot").get<std::uint64_t>();
        result.value.value = rpc.value.at("value").get<std::uint64_t>();
    }
    return result;
}

RpcResult<std::uint64_t> RpcClient::get_block_height(std::optional<std::string> commitment) const {
    const auto rpc = call("getBlockHeight", block_height_params(std::move(commitment)));
    RpcResult<std::uint64_t> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = rpc.value.get<std::uint64_t>();
    }
    return result;
}

RpcResult<BlockInfo> RpcClient::get_block(
    std::uint64_t slot,
    std::optional<std::string> commitment,
    const std::string& transaction_details,
    bool block_rewards,
    int max_supported_transaction_version) const {
    const auto rpc = call("getBlock", block_params(slot, std::move(commitment), transaction_details, block_rewards, max_supported_transaction_version));
    RpcResult<BlockInfo> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = parse_block_info(rpc.value);
    }
    return result;
}

RpcResult<ContextValue<BlockProductionInfo>> RpcClient::get_block_production(
    std::optional<std::string> identity,
    std::optional<std::uint64_t> first_slot,
    std::optional<std::uint64_t> last_slot,
    std::optional<std::string> commitment) const {
    const auto rpc = call("getBlockProduction", block_production_params(std::move(identity), first_slot, last_slot, std::move(commitment)));
    RpcResult<ContextValue<BlockProductionInfo>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value.slot = rpc.value.at("context").at("slot").get<std::uint64_t>();
        result.value.value = parse_block_production_info(rpc.value.at("value"));
    }
    return result;
}

RpcResult<BlockCommitment> RpcClient::get_block_commitment(std::uint64_t slot) const {
    const auto rpc = call("getBlockCommitment", block_commitment_params(slot));
    RpcResult<BlockCommitment> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = parse_block_commitment(rpc.value);
    }
    return result;
}

RpcResult<std::vector<std::uint64_t>> RpcClient::get_blocks(
    std::uint64_t start_slot,
    std::optional<std::uint64_t> end_slot,
    std::optional<std::string> commitment) const {
    const auto rpc = call("getBlocks", blocks_params(start_slot, end_slot, std::move(commitment)));
    RpcResult<std::vector<std::uint64_t>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = rpc.value.get<std::vector<std::uint64_t>>();
    }
    return result;
}

RpcResult<std::vector<std::uint64_t>> RpcClient::get_blocks_with_limit(
    std::uint64_t start_slot,
    std::uint64_t limit,
    std::optional<std::string> commitment) const {
    const auto rpc = call("getBlocksWithLimit", blocks_with_limit_params(start_slot, limit, std::move(commitment)));
    RpcResult<std::vector<std::uint64_t>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = rpc.value.get<std::vector<std::uint64_t>>();
    }
    return result;
}

RpcResult<std::uint64_t> RpcClient::get_minimum_balance_for_rent_exemption(
    std::uint64_t account_data_size,
    std::optional<std::string> commitment) const {
    const auto rpc = call(
        "getMinimumBalanceForRentExemption",
        minimum_balance_for_rent_exemption_params(account_data_size, std::move(commitment)));
    RpcResult<std::uint64_t> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = rpc.value.get<std::uint64_t>();
    }
    return result;
}

RpcResult<ContextValue<bool>> RpcClient::is_blockhash_valid(
    const std::string& blockhash,
    std::optional<std::string> commitment) const {
    const auto rpc = call("isBlockhashValid", blockhash_valid_params(blockhash, std::move(commitment)));
    RpcResult<ContextValue<bool>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value.slot = rpc.value.at("context").at("slot").get<std::uint64_t>();
        result.value.value = rpc.value.at("value").get<bool>();
    }
    return result;
}

RpcResult<std::uint64_t> RpcClient::get_minimum_ledger_slot() const {
    const auto rpc = call("minimumLedgerSlot");
    RpcResult<std::uint64_t> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = rpc.value.get<std::uint64_t>();
    }
    return result;
}

RpcResult<std::uint64_t> RpcClient::get_max_retransmit_slot() const {
    const auto rpc = call("getMaxRetransmitSlot");
    RpcResult<std::uint64_t> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = rpc.value.get<std::uint64_t>();
    }
    return result;
}

RpcResult<std::uint64_t> RpcClient::get_max_shred_insert_slot() const {
    const auto rpc = call("getMaxShredInsertSlot");
    RpcResult<std::uint64_t> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = rpc.value.get<std::uint64_t>();
    }
    return result;
}

RpcResult<ContextValue<std::vector<LargeAccount>>> RpcClient::get_largest_accounts(
    std::optional<AccountFilterType> filter,
    std::optional<std::string> commitment) const {
    const auto rpc = call("getLargestAccounts", largest_accounts_params(filter, std::move(commitment)));
    RpcResult<ContextValue<std::vector<LargeAccount>>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value.slot = rpc.value.at("context").at("slot").get<std::uint64_t>();
        const auto& values = rpc.value.at("value");
        result.value.value.reserve(values.size());
        for (const auto& item : values) {
            result.value.value.push_back(parse_large_account(item));
        }
    }
    return result;
}

RpcResult<std::vector<PerformanceSample>> RpcClient::get_recent_performance_samples(std::uint64_t limit) const {
    const auto rpc = call("getRecentPerformanceSamples", recent_performance_samples_params(limit));
    RpcResult<std::vector<PerformanceSample>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        const auto& values = rpc.value;
        result.value.reserve(values.size());
        for (const auto& item : values) {
            result.value.push_back(parse_performance_sample(item));
        }
    }
    return result;
}

RpcResult<std::uint64_t> RpcClient::get_slot(std::optional<std::string> commitment) const {
    const auto rpc = call("getSlot", slot_params(std::move(commitment)));
    RpcResult<std::uint64_t> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = rpc.value.get<std::uint64_t>();
    }
    return result;
}

RpcResult<std::string> RpcClient::get_slot_leader(std::optional<std::string> commitment) const {
    const auto rpc = call("getSlotLeader", slot_params(std::move(commitment)));
    RpcResult<std::string> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = rpc.value.get<std::string>();
    }
    return result;
}

RpcResult<std::vector<std::string>> RpcClient::get_slot_leaders(
    std::uint64_t start,
    std::uint64_t limit,
    std::optional<std::string> commitment) const {
    const auto rpc = call("getSlotLeaders", slot_leaders_params(start, limit, std::move(commitment)));
    RpcResult<std::vector<std::string>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = rpc.value.get<std::vector<std::string>>();
    }
    return result;
}

RpcResult<std::vector<ConfirmedSignatureInfo>> RpcClient::get_signatures_for_address(
    const wallet::PublicKey& account,
    std::uint64_t limit,
    std::optional<std::string> before,
    std::optional<std::string> until,
    std::optional<std::string> commitment) const {
    const auto rpc = call(
        "getSignaturesForAddress",
        signatures_for_address_params(account, limit, std::move(before), std::move(until), std::move(commitment)));
    RpcResult<std::vector<ConfirmedSignatureInfo>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value.reserve(rpc.value.size());
        for (const auto& item : rpc.value) {
            result.value.push_back(parse_confirmed_signature_info(item));
        }
    }
    return result;
}

RpcResult<ContextValue<std::vector<std::optional<SignatureStatusInfo>>>> RpcClient::get_signature_statuses(
    const std::vector<std::string>& transaction_hashes,
    bool search_transaction_history) const {
    const auto rpc = call(
        "getSignatureStatuses",
        signature_statuses_params(transaction_hashes, search_transaction_history));
    RpcResult<ContextValue<std::vector<std::optional<SignatureStatusInfo>>>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value.slot = rpc.value.at("context").at("slot").get<std::uint64_t>();
        const auto& values = rpc.value.at("value");
        result.value.value.reserve(values.size());
        for (const auto& item : values) {
            result.value.value.push_back(parse_signature_status_info(item));
        }
    }
    return result;
}

RpcResult<ContextValue<SupplyInfo>> RpcClient::get_supply(std::optional<std::string> commitment) const {
    const auto rpc = call("getSupply", supply_params(std::move(commitment)));
    RpcResult<ContextValue<SupplyInfo>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value.slot = rpc.value.at("context").at("slot").get<std::uint64_t>();
        result.value.value = parse_supply_info(rpc.value.at("value"));
    }
    return result;
}

RpcResult<std::string> RpcClient::request_airdrop(
    const wallet::PublicKey& pubkey,
    std::uint64_t lamports,
    std::optional<std::string> commitment) const {
    const auto rpc = call("requestAirdrop", request_airdrop_params(pubkey, lamports, std::move(commitment)));
    RpcResult<std::string> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = rpc.value.get<std::string>();
    }
    return result;
}

RpcResult<TransactionMetaSlotInfo> RpcClient::get_transaction(
    const std::string& signature,
    std::optional<std::string> commitment,
    int max_supported_transaction_version,
    const std::string& encoding) const {
    const auto rpc = call(
        "getTransaction",
        transaction_params(signature, std::move(commitment), max_supported_transaction_version, encoding));
    RpcResult<TransactionMetaSlotInfo> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = parse_transaction_meta_slot_info(rpc.value);
    }
    return result;
}

RpcResult<std::uint64_t> RpcClient::get_transaction_count(std::optional<std::string> commitment) const {
    const auto rpc = call("getTransactionCount", block_height_params(std::move(commitment)));
    RpcResult<std::uint64_t> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = rpc.value.get<std::uint64_t>();
    }
    return result;
}

RpcResult<NodeVersion> RpcClient::get_version() const {
    const auto rpc = call("getVersion");
    RpcResult<NodeVersion> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = parse_node_version(rpc.value);
    }
    return result;
}

ProgramAccount parse_program_account(const nlohmann::json& value) {
    ProgramAccount program_account;
    program_account.account = parse_account_info(value.at("account"));
    program_account.public_key = value.at("pubkey").get<std::string>();
    return program_account;
}

RpcResult<nlohmann::json> RpcClient::get_account_info(const wallet::PublicKey& key) const {
    return call("getAccountInfo", nlohmann::json::array({
        key.to_base58(),
        { {"encoding", "base64"} }
    }));
}

RpcResult<ContextValue<AccountInfo>> RpcClient::get_account_info(
    const wallet::PublicKey& key,
    std::optional<std::string> commitment,
    BinaryEncoding encoding) const {
    const auto rpc = call("getAccountInfo", account_info_params(key, std::move(commitment), encoding));
    RpcResult<ContextValue<AccountInfo>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value.slot = rpc.value.at("context").at("slot").get<std::uint64_t>();
        result.value.value = parse_account_info(rpc.value.at("value"));
    }
    return result;
}

RpcResult<ContextValue<TokenBalance>> RpcClient::get_token_supply(
    const wallet::PublicKey& token_mint,
    std::optional<std::string> commitment) const {
    const auto rpc = call("getTokenSupply", token_supply_params(token_mint, std::move(commitment)));
    RpcResult<ContextValue<TokenBalance>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value.slot = rpc.value.at("context").at("slot").get<std::uint64_t>();
        result.value.value = parse_token_balance(rpc.value.at("value"));
    }
    return result;
}

RpcResult<ContextValue<TokenBalance>> RpcClient::get_token_account_balance(
    const wallet::PublicKey& key,
    std::optional<std::string> commitment) const {
    const auto rpc = call("getTokenAccountBalance", token_account_balance_params(key, std::move(commitment)));
    RpcResult<ContextValue<TokenBalance>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value.slot = rpc.value.at("context").at("slot").get<std::uint64_t>();
        result.value.value = parse_token_balance(rpc.value.at("value"));
    }
    return result;
}

RpcResult<ContextValue<std::vector<TokenAccount>>> RpcClient::get_token_accounts_by_owner(
    const wallet::PublicKey& owner,
    std::optional<wallet::PublicKey> token_mint,
    std::optional<wallet::PublicKey> token_program_id,
    std::optional<std::string> commitment) const {
    const auto rpc = call(
        "getTokenAccountsByOwner",
        token_accounts_by_owner_params(owner, std::move(token_mint), std::move(token_program_id), std::move(commitment)));
    RpcResult<ContextValue<std::vector<TokenAccount>>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value.slot = rpc.value.at("context").at("slot").get<std::uint64_t>();
        const auto& values = rpc.value.at("value");
        result.value.value.reserve(values.size());
        for (const auto& item : values) {
            result.value.value.push_back(parse_token_account(item));
        }
    }
    return result;
}

RpcResult<ContextValue<std::vector<TokenAccount>>> RpcClient::get_token_accounts_by_delegate(
    const wallet::PublicKey& owner,
    std::optional<wallet::PublicKey> token_mint,
    std::optional<wallet::PublicKey> token_program_id,
    std::optional<std::string> commitment) const {
    const auto rpc = call(
        "getTokenAccountsByDelegate",
        token_accounts_by_delegate_params(owner, std::move(token_mint), std::move(token_program_id), std::move(commitment)));
    RpcResult<ContextValue<std::vector<TokenAccount>>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value.slot = rpc.value.at("context").at("slot").get<std::uint64_t>();
        const auto& values = rpc.value.at("value");
        result.value.value.reserve(values.size());
        for (const auto& item : values) {
            result.value.value.push_back(parse_token_account(item));
        }
    }
    return result;
}

RpcResult<ContextValue<TokenAccountInfo>> RpcClient::get_token_account_info(
    const wallet::PublicKey& key,
    std::optional<std::string> commitment) const {
    const auto rpc = call("getAccountInfo", parsed_account_info_params(key, std::move(commitment)));
    RpcResult<ContextValue<TokenAccountInfo>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value.slot = rpc.value.at("context").at("slot").get<std::uint64_t>();
        result.value.value = parse_token_account_info(rpc.value.at("value"));
    }
    return result;
}

RpcResult<ContextValue<TokenMintInfo>> RpcClient::get_token_mint_info(
    const wallet::PublicKey& key,
    std::optional<std::string> commitment) const {
    const auto rpc = call("getAccountInfo", parsed_account_info_params(key, std::move(commitment)));
    RpcResult<ContextValue<TokenMintInfo>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value.slot = rpc.value.at("context").at("slot").get<std::uint64_t>();
        result.value.value = parse_token_mint_info(rpc.value.at("value"));
    }
    return result;
}

RpcResult<ContextValue<std::vector<LargeTokenAccount>>> RpcClient::get_token_largest_accounts(
    const wallet::PublicKey& token_mint,
    std::optional<std::string> commitment) const {
    const auto rpc = call("getTokenLargestAccounts", token_largest_accounts_params(token_mint, std::move(commitment)));
    RpcResult<ContextValue<std::vector<LargeTokenAccount>>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value.slot = rpc.value.at("context").at("slot").get<std::uint64_t>();
        const auto& values = rpc.value.at("value");
        result.value.value.reserve(values.size());
        for (const auto& item : values) {
            result.value.value.push_back(parse_large_token_account(item));
        }
    }
    return result;
}

RpcResult<VoteAccounts> RpcClient::get_vote_accounts(
    std::optional<std::string> vote_pubkey,
    std::optional<std::string> commitment) const {
    const auto rpc = call("getVoteAccounts", vote_accounts_params(std::move(vote_pubkey), std::move(commitment)));
    RpcResult<VoteAccounts> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        const auto& current = rpc.value.at("current");
        result.value.current.reserve(current.size());
        for (const auto& item : current) {
            result.value.current.push_back(parse_vote_account(item));
        }
        const auto& delinquent = rpc.value.at("delinquent");
        result.value.delinquent.reserve(delinquent.size());
        for (const auto& item : delinquent) {
            result.value.delinquent.push_back(parse_vote_account(item));
        }
    }
    return result;
}

RpcResult<ContextValue<SimulationLogs>> RpcClient::simulate_transaction(
    const std::string& transaction,
    bool sig_verify,
    std::optional<std::string> commitment,
    bool replace_recent_blockhash,
    std::optional<std::vector<std::string>> accounts_to_return) const {
    const auto rpc = call(
        "simulateTransaction",
        simulate_transaction_params(
            transaction,
            sig_verify,
            std::move(commitment),
            replace_recent_blockhash,
            std::move(accounts_to_return)));
    RpcResult<ContextValue<SimulationLogs>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value.slot = rpc.value.at("context").at("slot").get<std::uint64_t>();
        result.value.value = parse_simulation_logs(rpc.value.at("value"));
    }
    return result;
}

RpcResult<ContextValue<SimulationLogs>> RpcClient::simulate_transaction(
    const std::vector<std::uint8_t>& transaction_bytes,
    bool sig_verify,
    std::optional<std::string> commitment,
    bool replace_recent_blockhash,
    std::optional<std::vector<std::string>> accounts_to_return) const {
    return simulate_transaction(
        core::base64_encode(transaction_bytes),
        sig_verify,
        std::move(commitment),
        replace_recent_blockhash,
        std::move(accounts_to_return));
}

RpcResult<std::string> RpcClient::send_transaction(
    const std::string& transaction,
    bool skip_preflight,
    std::optional<std::string> preflight_commitment) const {
    const auto rpc = call("sendTransaction", send_transaction_params(transaction, skip_preflight, std::move(preflight_commitment)));

    RpcResult<std::string> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value = rpc.value.get<std::string>();
    }
    return result;
}

RpcResult<std::string> RpcClient::send_transaction(
    const std::vector<std::uint8_t>& transaction_bytes,
    bool skip_preflight,
    std::optional<std::string> preflight_commitment) const {
    return send_transaction(
        core::base64_encode(transaction_bytes),
        skip_preflight,
        std::move(preflight_commitment));
}

nlohmann::json send_transaction_params(
    const std::string& transaction,
    bool skip_preflight,
    std::optional<std::string> preflight_commitment) {
    nlohmann::json config = {
        {"encoding", "base64"}
    };
    if (skip_preflight) {
        config["skipPreflight"] = true;
    }
    if (preflight_commitment.has_value() && *preflight_commitment != "finalized") {
        config["preflightCommitment"] = *preflight_commitment;
    }
    return nlohmann::json::array({transaction, std::move(config)});
}

std::string cluster_url(Cluster cluster) {
    switch (cluster) {
    case Cluster::Devnet:
        return "https://api.devnet.solana.com";
    case Cluster::Testnet:
        return "https://api.testnet.solana.com";
    case Cluster::Mainnet:
    default:
        return "https://api.mainnet-beta.solana.com";
    }
}

std::unique_ptr<RpcClient> make_rpc_client(Cluster cluster) {
    return std::make_unique<RpcClient>(cluster_url(cluster));
}

std::unique_ptr<RpcClient> make_rpc_client(std::string endpoint) {
    return std::make_unique<RpcClient>(std::move(endpoint));
}

nlohmann::json token_account_balance_params(
    const wallet::PublicKey& key,
    std::optional<std::string> commitment) {
    auto params = nlohmann::json::array({key.to_base58()});
    if (commitment.has_value()) {
        params.push_back(nlohmann::json{{"commitment", *commitment}});
    }
    return params;
}

nlohmann::json token_accounts_by_owner_params(
    const wallet::PublicKey& owner,
    std::optional<wallet::PublicKey> token_mint,
    std::optional<wallet::PublicKey> token_program_id,
    std::optional<std::string> commitment) {
    if (!token_mint.has_value() && !token_program_id.has_value()) {
        throw std::invalid_argument("either token_program_id or token_mint must be set");
    }

    nlohmann::json filter = nlohmann::json::object();
    if (token_mint.has_value()) {
        filter["mint"] = token_mint->to_base58();
    }
    if (token_program_id.has_value()) {
        filter["programId"] = token_program_id->to_base58();
    }

    nlohmann::json options = nlohmann::json::object();
    if (commitment.has_value()) {
        options["commitment"] = *commitment;
    }
    options["encoding"] = "jsonParsed";

    return nlohmann::json::array({owner.to_base58(), std::move(filter), std::move(options)});
}

nlohmann::json token_accounts_by_delegate_params(
    const wallet::PublicKey& owner,
    std::optional<wallet::PublicKey> token_mint,
    std::optional<wallet::PublicKey> token_program_id,
    std::optional<std::string> commitment) {
    return token_accounts_by_owner_params(owner, std::move(token_mint), std::move(token_program_id), std::move(commitment));
}

nlohmann::json parsed_account_info_params(
    const wallet::PublicKey& key,
    std::optional<std::string> commitment) {
    return account_info_params(key, std::move(commitment), BinaryEncoding::JsonParsed);
}

nlohmann::json account_info_params(
    const wallet::PublicKey& key,
    std::optional<std::string> commitment,
    BinaryEncoding encoding) {
    nlohmann::json options = nlohmann::json{{"encoding", encoding_name(encoding)}};
    if (commitment.has_value()) {
        options["commitment"] = *commitment;
    }
    return nlohmann::json::array({key.to_base58(), std::move(options)});
}

nlohmann::json multiple_accounts_params(
    const std::vector<std::string>& accounts,
    std::optional<std::string> commitment) {
    auto params = nlohmann::json::array({accounts, nlohmann::json{{"encoding", "base64"}}});
    if (commitment.has_value()) {
        params.at(1)["commitment"] = *commitment;
    }
    return params;
}

nlohmann::json program_accounts_params(
    const std::string& pubkey,
    std::optional<std::string> commitment,
    std::optional<std::uint64_t> data_size,
    std::optional<std::vector<MemCmp>> mem_cmp_list) {
    nlohmann::json config = nlohmann::json{{"encoding", "base64"}};
    nlohmann::json filters = nlohmann::json::array();
    if (data_size.has_value()) {
        filters.push_back(nlohmann::json{{"dataSize", *data_size}});
    }
    if (mem_cmp_list.has_value()) {
        for (const auto& filter : *mem_cmp_list) {
            filters.push_back(nlohmann::json{{"memcmp", {{"offset", filter.offset}, {"bytes", filter.bytes}}}});
        }
    }
    if (!filters.empty()) {
        config["filters"] = std::move(filters);
    }
    if (commitment.has_value()) {
        config["commitment"] = *commitment;
    }
    return nlohmann::json::array({pubkey, std::move(config)});
}

RpcResult<ContextValue<std::vector<AccountInfo>>> RpcClient::get_multiple_accounts(
    const std::vector<std::string>& accounts,
    std::optional<std::string> commitment) const {
    const auto rpc = call("getMultipleAccounts", multiple_accounts_params(accounts, std::move(commitment)));
    RpcResult<ContextValue<std::vector<AccountInfo>>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value.slot = rpc.value.at("context").at("slot").get<std::uint64_t>();
        const auto& values = rpc.value.at("value");
        result.value.value.reserve(values.size());
        for (const auto& item : values) {
            result.value.value.push_back(parse_account_info(item));
        }
    }
    return result;
}

RpcResult<std::vector<ProgramAccount>> RpcClient::get_program_accounts(
    const std::string& pubkey,
    std::optional<std::string> commitment,
    std::optional<std::uint64_t> data_size,
    std::optional<std::vector<MemCmp>> mem_cmp_list) const {
    const auto rpc = call("getProgramAccounts", program_accounts_params(pubkey, std::move(commitment), data_size, std::move(mem_cmp_list)));
    RpcResult<std::vector<ProgramAccount>> result;
    result.raw = rpc.raw;
    result.error = rpc.error;
    result.success = rpc.success;
    if (rpc.success) {
        result.value.reserve(rpc.value.size());
        for (const auto& item : rpc.value) {
            result.value.push_back(parse_program_account(item));
        }
    }
    return result;
}

nlohmann::json token_largest_accounts_params(
    const wallet::PublicKey& token_mint,
    std::optional<std::string> commitment) {
    auto params = nlohmann::json::array({token_mint.to_base58()});
    if (commitment.has_value()) {
        params.push_back(nlohmann::json{{"commitment", *commitment}});
    }
    return params;
}

nlohmann::json token_supply_params(
    const wallet::PublicKey& token_mint,
    std::optional<std::string> commitment) {
    return token_account_balance_params(token_mint, std::move(commitment));
}

nlohmann::json latest_blockhash_params(std::optional<std::string> commitment) {
    return block_height_params(std::move(commitment));
}

nlohmann::json epoch_info_params(std::optional<std::string> commitment) {
    return block_height_params(std::move(commitment));
}

nlohmann::json leader_schedule_params(
    std::optional<std::uint64_t> slot,
    std::optional<std::string> identity,
    std::optional<std::string> commitment) {
    const bool include_commitment = commitment.has_value() && *commitment != "finalized";
    const bool include_identity = identity.has_value();

    if (!slot.has_value() && !include_identity && !include_commitment) {
        return nlohmann::json::array();
    }

    nlohmann::json params = nlohmann::json::array();
    if (slot.has_value()) {
        params.push_back(*slot);
    }

    if (include_identity || include_commitment) {
        nlohmann::json config = nlohmann::json::object();
        if (include_identity) {
            config["identity"] = *identity;
        }
        if (include_commitment) {
            config["commitment"] = *commitment;
        }
        params.push_back(std::move(config));
    }

    return params;
}

nlohmann::json inflation_governor_params(std::optional<std::string> commitment) {
    return block_height_params(std::move(commitment));
}

nlohmann::json inflation_reward_params(
    const std::vector<std::string>& addresses,
    std::uint64_t epoch,
    std::optional<std::string> commitment) {
    nlohmann::json params = nlohmann::json::array({addresses});
    const bool include_commitment = commitment.has_value() && *commitment != "finalized";
    const bool include_epoch = epoch > 0;

    if (include_commitment || include_epoch) {
        nlohmann::json config = nlohmann::json::object();
        if (include_commitment) {
            config["commitment"] = *commitment;
        }
        if (include_epoch) {
            config["epoch"] = epoch;
        }
        params.push_back(std::move(config));
    }

    return params;
}

nlohmann::json block_height_params(std::optional<std::string> commitment) {
    if (!commitment.has_value()) {
        return nlohmann::json::array();
    }
    return nlohmann::json::array({nlohmann::json{{"commitment", *commitment}}});
}

nlohmann::json block_params(
    std::uint64_t slot,
    std::optional<std::string> commitment,
    const std::string& transaction_details,
    bool block_rewards,
    int max_supported_transaction_version) {
    if (commitment.has_value() && *commitment == "processed") {
        throw std::invalid_argument("Commitment.Processed is not supported for this method.");
    }

    nlohmann::json options = {
        {"encoding", "json"},
        {"maxSupportedTransactionVersion", max_supported_transaction_version}
    };
    if (transaction_details != "full") {
        options["transactionDetails"] = transaction_details;
    }
    if (block_rewards) {
        options["rewards"] = true;
    }
    if (commitment.has_value()) {
        options["commitment"] = *commitment;
    }
    return nlohmann::json::array({slot, std::move(options)});
}

nlohmann::json block_production_params(
    std::optional<std::string> identity,
    std::optional<std::uint64_t> first_slot,
    std::optional<std::uint64_t> last_slot,
    std::optional<std::string> commitment) {
    nlohmann::json config = nlohmann::json::object();
    if (commitment.has_value() && *commitment != "finalized") {
        config["commitment"] = *commitment;
    }
    if (identity.has_value() && !identity->empty()) {
        config["identity"] = *identity;
    }
    if (first_slot.has_value()) {
        nlohmann::json range = nlohmann::json{{"firstSlot", *first_slot}};
        if (last_slot.has_value()) {
            range["lastSlot"] = *last_slot;
        }
        config["range"] = std::move(range);
    } else if (last_slot.has_value()) {
        throw std::invalid_argument("Range parameters are optional, but the lastSlot argument must be paired with a firstSlot.");
    }

    if (config.empty()) {
        return nlohmann::json::array();
    }
    return nlohmann::json::array({std::move(config)});
}

nlohmann::json block_time_params(std::uint64_t slot) {
    return nlohmann::json::array({slot});
}

nlohmann::json fee_for_message_params(
    const std::string& message,
    std::optional<std::string> commitment) {
    auto params = nlohmann::json::array({message});
    if (commitment.has_value()) {
        params.push_back(nlohmann::json{{"commitment", *commitment}});
    }
    return params;
}

nlohmann::json block_commitment_params(std::uint64_t slot) {
    return nlohmann::json::array({slot});
}

nlohmann::json blocks_params(
    std::uint64_t start_slot,
    std::optional<std::uint64_t> end_slot,
    std::optional<std::string> commitment) {
    auto params = nlohmann::json::array({start_slot});
    if (end_slot.has_value()) {
        params.push_back(*end_slot);
    }
    if (commitment.has_value()) {
        params.push_back(nlohmann::json{{"commitment", *commitment}});
    }
    return params;
}

nlohmann::json blocks_with_limit_params(
    std::uint64_t start_slot,
    std::uint64_t limit,
    std::optional<std::string> commitment) {
    auto params = nlohmann::json::array({start_slot, limit});
    if (commitment.has_value()) {
        params.push_back(nlohmann::json{{"commitment", *commitment}});
    }
    return params;
}

nlohmann::json minimum_balance_for_rent_exemption_params(
    std::uint64_t account_data_size,
    std::optional<std::string> commitment) {
    auto params = nlohmann::json::array({account_data_size});
    if (commitment.has_value()) {
        params.push_back(nlohmann::json{{"commitment", *commitment}});
    }
    return params;
}

nlohmann::json blockhash_valid_params(
    const std::string& blockhash,
    std::optional<std::string> commitment) {
    auto params = nlohmann::json::array({blockhash});
    if (commitment.has_value()) {
        params.push_back(nlohmann::json{{"commitment", *commitment}});
    }
    return params;
}

nlohmann::json largest_accounts_params(
    std::optional<AccountFilterType> filter,
    std::optional<std::string> commitment) {
    if (!filter.has_value() && !commitment.has_value()) {
        return nlohmann::json::array();
    }

    nlohmann::json options = nlohmann::json::object();
    if (filter.has_value()) {
        options["filter"] = account_filter_name(*filter);
    }
    if (commitment.has_value()) {
        options["commitment"] = *commitment;
    }
    return nlohmann::json::array({std::move(options)});
}

nlohmann::json recent_performance_samples_params(std::uint64_t limit) {
    return nlohmann::json::array({limit});
}

nlohmann::json slot_params(std::optional<std::string> commitment) {
    return block_height_params(std::move(commitment));
}

nlohmann::json slot_leaders_params(
    std::uint64_t start,
    std::uint64_t limit,
    std::optional<std::string> commitment) {
    auto params = nlohmann::json::array({start, limit});
    if (commitment.has_value()) {
        params.push_back(nlohmann::json{{"commitment", *commitment}});
    }
    return params;
}

nlohmann::json signatures_for_address_params(
    const wallet::PublicKey& account,
    std::uint64_t limit,
    std::optional<std::string> before,
    std::optional<std::string> until,
    std::optional<std::string> commitment) {
    if (commitment.has_value() && *commitment == "processed") {
        throw std::invalid_argument("getSignaturesForAddress does not support processed commitment");
    }

    nlohmann::json options = nlohmann::json::object();
    options["limit"] = limit;
    if (before.has_value()) {
        options["before"] = *before;
    }
    if (until.has_value()) {
        options["until"] = *until;
    }
    if (commitment.has_value()) {
        options["commitment"] = *commitment;
    }
    return nlohmann::json::array({account.to_base58(), std::move(options)});
}

nlohmann::json signature_statuses_params(
    const std::vector<std::string>& transaction_hashes,
    bool search_transaction_history) {
    auto params = nlohmann::json::array({transaction_hashes});
    if (search_transaction_history) {
        params.push_back(nlohmann::json{{"searchTransactionHistory", true}});
    }
    return params;
}

nlohmann::json supply_params(std::optional<std::string> commitment) {
    return block_height_params(std::move(commitment));
}

nlohmann::json request_airdrop_params(
    const wallet::PublicKey& pubkey,
    std::uint64_t lamports,
    std::optional<std::string> commitment) {
    auto params = nlohmann::json::array({pubkey.to_base58(), lamports});
    if (commitment.has_value()) {
        params.push_back(nlohmann::json{{"commitment", *commitment}});
    }
    return params;
}

nlohmann::json vote_accounts_params(
    std::optional<std::string> vote_pubkey,
    std::optional<std::string> commitment) {
    const bool include_commitment = commitment.has_value() && *commitment != "finalized";
    const bool include_vote_pubkey = vote_pubkey.has_value();
    if (!include_commitment && !include_vote_pubkey) {
        return nlohmann::json::array();
    }

    nlohmann::json config = nlohmann::json::object();
    if (include_commitment) {
        config["commitment"] = *commitment;
    }
    if (include_vote_pubkey) {
        config["votePubkey"] = *vote_pubkey;
    }
    return nlohmann::json::array({std::move(config)});
}

nlohmann::json simulate_transaction_params(
    const std::string& transaction,
    bool sig_verify,
    std::optional<std::string> commitment,
    bool replace_recent_blockhash,
    std::optional<std::vector<std::string>> accounts_to_return) {
    if (sig_verify && replace_recent_blockhash) {
        throw std::invalid_argument("Parameters sigVerify and replaceRecentBlockhash are incompatible, only one can be set to true.");
    }

    nlohmann::json config = {
        {"encoding", "base64"}
    };
    if (sig_verify) {
        config["sigVerify"] = true;
    }
    if (commitment.has_value() && *commitment != "finalized") {
        config["commitment"] = *commitment;
    }
    if (replace_recent_blockhash) {
        config["replaceRecentBlockhash"] = true;
    }
    if (accounts_to_return.has_value()) {
        config["accounts"] = nlohmann::json{
            {"encoding", "base64"},
            {"addresses", *accounts_to_return}
        };
    }
    return nlohmann::json::array({transaction, std::move(config)});
}

nlohmann::json transaction_params(
    const std::string& signature,
    std::optional<std::string> commitment,
    int max_supported_transaction_version,
    const std::string& encoding) {
    nlohmann::json options = {
        {"encoding", encoding},
        {"maxSupportedTransactionVersion", max_supported_transaction_version}
    };
    if (commitment.has_value()) {
        options["commitment"] = *commitment;
    }
    return nlohmann::json::array({signature, std::move(options)});
}

} // namespace rpc
} // namespace solanatools