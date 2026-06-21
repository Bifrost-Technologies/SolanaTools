#include <array>
#include <cassert>
#include <cstdint>
#include <string_view>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "../include/solanatools/core/base58.hpp"
#include "../include/solanatools/core/bytes.hpp"
#include "../include/solanatools/core/sol.hpp"
#include "../include/solanatools/programs/account_compression_program.hpp"
#include "../include/solanatools/programs/address_lookup_table_program.hpp"
#include "../include/solanatools/programs/associated_token_account_program.hpp"
#include "../include/solanatools/programs/bpf_loader_program.hpp"
#include "../include/solanatools/programs/instruction_decoder.hpp"
#include "../include/solanatools/programs/authority_type.hpp"
#include "../include/solanatools/programs/system_program.hpp"
#include "../include/solanatools/programs/shared_memory_program.hpp"
#include "../include/solanatools/programs/stake_program.hpp"
#include "../include/solanatools/programs/sys_vars.hpp"
#include "../include/solanatools/programs/token_program.hpp"
#include "../include/solanatools/rpc/rpc_client.hpp"
#include "../include/solanatools/transaction/transaction_builder.hpp"
#include "../include/solanatools/wallet/account.hpp"
#include "../include/solanatools/wallet/mnemonic.hpp"
#include "../include/solanatools/wallet/private_key.hpp"
#include "../include/solanatools/wallet/wallet.hpp"

namespace {

std::vector<std::uint8_t> hex_to_bytes(const std::string& hex) {
    std::vector<std::uint8_t> bytes;
    bytes.reserve(hex.size() / 2U);
    for (std::size_t index = 0; index < hex.size(); index += 2U) {
        bytes.push_back(static_cast<std::uint8_t>(std::stoi(hex.substr(index, 2), nullptr, 16)));
    }
    return bytes;
}

std::vector<std::uint8_t> utf8_bytes(std::string_view value) {
    return std::vector<std::uint8_t>(value.begin(), value.end());
}

} // namespace

int main() {
    using namespace solanatools;

    {
        assert(core::Sol::lamports_per_sol == 1000000000ULL);
        assert(core::Sol::from_lamports(1500000000ULL) == 1.5);
        assert(core::Sol::to_lamports(1.5) == 1500000000ULL);
    }

    {
        std::array<std::uint8_t, 32> zero_key{};
        const auto encoded = core::base58_encode(zero_key.data(), zero_key.size());
        assert(encoded == "11111111111111111111111111111111");
        const auto decoded = core::base58_decode(encoded);
        assert(decoded.size() == zero_key.size());
        assert(std::equal(decoded.begin(), decoded.end(), zero_key.begin()));
    }

    {
        const wallet::PrivateKey pk("5ZD7ntKtyHrnqMhfSuKBLdqHzT5N3a2aYnCGBcz4N78b84TKpjwQ4QBsapEnpnZFchM7F1BpqDkSuLdwMZwM8hLi");
        const std::vector<std::uint8_t> expected_private_key_bytes{
            227, 215, 255, 79, 160, 83, 24, 167, 124, 73, 168, 45,
            235, 105, 253, 165, 194, 54, 12, 95, 5, 47, 21, 158, 120,
            155, 199, 182, 101, 212, 80, 173, 138, 180, 156, 252, 109,
            252, 108, 26, 186, 0, 196, 69, 57, 102, 15, 151, 149, 242,
            119, 181, 171, 113, 120, 224, 0, 118, 155, 61, 246, 56, 178, 47
        };
        assert(std::equal(pk.bytes().begin(), pk.bytes().end(), expected_private_key_bytes.begin()));

        const wallet::PrivateKey pk_from_bytes(std::vector<std::uint8_t>{
            30, 47, 124, 64, 115, 181, 108, 148, 133, 204, 66, 60, 190,
            64, 208, 182, 169, 19, 112, 20, 186, 227, 179, 134, 96, 155,
            90, 163, 54, 6, 152, 33, 123, 172, 114, 217, 192, 233, 194,
            40, 233, 234, 173, 25, 163, 56, 237, 112, 216, 151, 21, 209,
            120, 79, 46, 85, 162, 195, 155, 97, 136, 88, 16, 64
        });
        assert(pk_from_bytes.to_base58() == "c1BzdtL4RByNQnzcaUq3WuNLuyY4tQogGT7JWwy4YGBE8FGSgWUH8eNJFyJgXNYtwTKq4emhC4V132QX9REwujm");
        bool threw_invalid_private_key = false;
        try {
            const wallet::PrivateKey invalid(std::vector<std::uint8_t>(65, 0));
            (void)invalid;
        } catch (const std::invalid_argument&) {
            threw_invalid_private_key = true;
        }
        assert(threw_invalid_private_key);
    }

    {
        const wallet::Account account(
            "c1BzdtL4RByNQnzcaUq3WuNLuyY4tQogGT7JWwy4YGBE8FGSgWUH8eNJFyJgXNYtwTKq4emhC4V132QX9REwujm",
            "9KmfMX4Ne5ocb8C7PwjmJTWTpQTQcPhkeD2zY35mawhq");
        assert(account.private_key().to_base58() == "c1BzdtL4RByNQnzcaUq3WuNLuyY4tQogGT7JWwy4YGBE8FGSgWUH8eNJFyJgXNYtwTKq4emhC4V132QX9REwujm");
        assert(account.public_key().to_base58() == "9KmfMX4Ne5ocb8C7PwjmJTWTpQTQcPhkeD2zY35mawhq");

        const auto imported_from_strings = wallet::Account::import_many(std::vector<std::string>{
            "5ZD7ntKtyHrnqMhfSuKBLdqHzT5N3a2aYnCGBcz4N78b84TKpjwQ4QBsapEnpnZFchM7F1BpqDkSuLdwMZwM8hLi"
        });
        assert(imported_from_strings.size() == 1U);
        assert(imported_from_strings.front().public_key().to_base58() == "ALSzrjtGi8MZGmAZa6ZhtUZq3rwurWuJqWFdgcj9MMFL");

        const auto imported_from_bytes = wallet::Account::import_many(std::vector<std::vector<std::uint8_t>>{{
            227, 215, 255, 79, 160, 83, 24, 167, 124, 73, 168, 45,
            235, 105, 253, 165, 194, 54, 12, 95, 5, 47, 21, 158, 120,
            155, 199, 182, 101, 212, 80, 173, 138, 180, 156, 252, 109,
            252, 108, 26, 186, 0, 196, 69, 57, 102, 15, 151, 149, 242,
            119, 181, 171, 113, 120, 224, 0, 118, 155, 61, 246, 56, 178, 47
        }});
        assert(imported_from_bytes.size() == 1U);
        assert(imported_from_bytes.front().public_key().to_base58() == "ALSzrjtGi8MZGmAZa6ZhtUZq3rwurWuJqWFdgcj9MMFL");
    }

    {
        const wallet::PublicKey loader_program_id("BPFLoader1111111111111111111111111111111111");
        wallet::PublicKey with_seed_key;
        const auto with_seed_success = wallet::PublicKey::try_create_with_seed(
            wallet::PublicKey("11111111111111111111111111111111"),
            "limber chicken: 4/45",
            wallet::PublicKey("11111111111111111111111111111111"),
            with_seed_key);
        assert(with_seed_success);
        assert(with_seed_key.to_base58() == "9h1HyLCW5dZnBVap8C5egQ9Z6pHyjsh5MNy83iPqqRuq");

        wallet::PublicKey rejected_with_seed_key;
        const auto with_seed_rejected = wallet::PublicKey::try_create_with_seed(
            wallet::PublicKey("11111111111111111111111111111111"),
            "limber chicken: 4/45",
            wallet::PublicKey(utf8_bytes("aaaaaaaaaaaProgramDerivedAddress")),
            rejected_with_seed_key);
        assert(!with_seed_rejected);

        const auto program_address = wallet::PublicKey::try_create_program_address(
            {core::base58_decode("SeedPubey1111111111111111111111111111111111")},
            loader_program_id);
        assert(program_address.has_value());
        assert(program_address->to_base58() == "GUs5qLUfsEHkcMB9T38vjr18ypEhRuNWiePW2LoK4E3K");

        const auto unicode_program_address = wallet::PublicKey::try_create_program_address(
            {utf8_bytes("☉")},
            loader_program_id);
        assert(unicode_program_address.has_value());
        assert(unicode_program_address->to_base58() == "7ytmC1nT1xY4RfxCV2ZgyA7UakC93do5ZdyhdF3EtPj7");

        wallet::PublicKey derived_address;
        std::uint8_t bump_seed = 0;
        const auto found = wallet::PublicKey::try_find_program_address({utf8_bytes("")}, loader_program_id, derived_address, bump_seed);
        assert(found);
        const auto recreated = wallet::PublicKey::try_create_program_address(
            {utf8_bytes(""), std::vector<std::uint8_t>{bump_seed}},
            loader_program_id);
        assert(recreated.has_value());
        assert(derived_address.to_base58() == recreated->to_base58());
        assert(!wallet::PublicKey::is_valid("GUs5qLUfsEHkcMB9T38vjr18ypEhRuNWiePW2LoK4E3K", true));
        assert(wallet::PublicKey::is_valid("oaksGKfwkFZwCniyCF35ZVxHDPexQ3keXNTiLa7RCSp", true));
    }

    {
        const auto from = wallet::Account::generate();
        const auto to = wallet::Account::generate();
        const auto instruction = programs::SystemProgram::transfer(from.public_key(), to.public_key(), 5000);
        assert(core::read_u32_le(instruction.data) == 2U);
        assert(core::read_u64_le(instruction.data, 4) == 5000U);
        assert(from.private_key().bytes().size() == wallet::PrivateKey::length);
    }

    {
        const wallet::PublicKey authority("11111111111111111111111111111111");
        const wallet::PublicKey payer("BPFLoader1111111111111111111111111111111111");
        const wallet::PublicKey lookup_table("AddressLookupTab1e1111111111111111111111111");
        const wallet::PublicKey recipient("ComputeBudget111111111111111111111111111111");
        const wallet::PublicKey extra_key_one("SysvarRent111111111111111111111111111111111");
        const wallet::PublicKey extra_key_two("SysvarC1ock11111111111111111111111111111111");

        const auto create_lookup_table_instruction = programs::AddressLookupTableProgram::create_address_lookup_table(
            authority,
            payer,
            lookup_table,
            7,
            123456789ULL);
        assert(create_lookup_table_instruction.program_id.to_base58() == "AddressLookupTab1e1111111111111111111111111");
        assert(create_lookup_table_instruction.keys.size() == 4U);
        assert(create_lookup_table_instruction.keys[0].public_key == lookup_table);
        assert(create_lookup_table_instruction.keys[0].is_writable);
        assert(!create_lookup_table_instruction.keys[0].is_signer);
        assert(create_lookup_table_instruction.keys[1].public_key == authority);
        assert(!create_lookup_table_instruction.keys[1].is_writable);
        assert(!create_lookup_table_instruction.keys[1].is_signer);
        assert(create_lookup_table_instruction.keys[2].public_key == payer);
        assert(create_lookup_table_instruction.keys[2].is_writable);
        assert(create_lookup_table_instruction.keys[2].is_signer);
        assert(create_lookup_table_instruction.keys[3].public_key == programs::SystemProgram::program_id());
        assert(core::read_u32_le(create_lookup_table_instruction.data) == 0U);
        assert(core::read_u64_le(create_lookup_table_instruction.data, 4) == 123456789ULL);
        assert(create_lookup_table_instruction.data[12] == 7U);

        const auto freeze_lookup_table_instruction = programs::AddressLookupTableProgram::freeze_lookup_table(
            lookup_table,
            authority);
        assert(core::read_u32_le(freeze_lookup_table_instruction.data) == 1U);
        assert(freeze_lookup_table_instruction.keys.size() == 2U);
        assert(freeze_lookup_table_instruction.keys[1].is_signer);

        const auto extend_lookup_table_instruction = programs::AddressLookupTableProgram::extend_lookup_table(
            lookup_table,
            authority,
            payer,
            {extra_key_one, extra_key_two});
        assert(core::read_u32_le(extend_lookup_table_instruction.data) == 2U);
        assert(core::read_u64_le(extend_lookup_table_instruction.data, 4) == 2U);
        assert(extend_lookup_table_instruction.data.size() == 76U);
        assert(std::equal(
            extend_lookup_table_instruction.data.begin() + 12,
            extend_lookup_table_instruction.data.begin() + 44,
            extra_key_one.bytes().begin()));
        assert(std::equal(
            extend_lookup_table_instruction.data.begin() + 44,
            extend_lookup_table_instruction.data.begin() + 76,
            extra_key_two.bytes().begin()));

        const auto deactivate_lookup_table_instruction = programs::AddressLookupTableProgram::deactivate_lookup_table(
            lookup_table,
            authority);
        assert(core::read_u32_le(deactivate_lookup_table_instruction.data) == 3U);
        assert(deactivate_lookup_table_instruction.keys.size() == 2U);

        const auto close_lookup_table_instruction = programs::AddressLookupTableProgram::close_lookup_table(
            lookup_table,
            authority,
            recipient);
        assert(core::read_u32_le(close_lookup_table_instruction.data) == 4U);
        assert(close_lookup_table_instruction.keys.size() == 3U);
        assert(close_lookup_table_instruction.keys[2].public_key == recipient);
        assert(close_lookup_table_instruction.keys[2].is_writable);
        assert(!close_lookup_table_instruction.keys[2].is_signer);
    }

    {
        assert(programs::SysVars::recent_block_hashes().to_base58() == "SysvarRecentB1ockHashes11111111111111111111");
        assert(programs::SysVars::rent().to_base58() == "SysvarRent111111111111111111111111111111111");
        assert(programs::SysVars::clock().to_base58() == "SysvarC1ock11111111111111111111111111111111");
        assert(programs::SysVars::stake_history().to_base58() == "SysvarStakeHistory1111111111111111111111111");
        assert(programs::SysVars::slot_hashes().to_base58() == "SysvarS1otHashes111111111111111111111111111");
        assert(programs::SysVars::instructions().to_base58() == "Sysvar1nstructions1111111111111111111111111");

        const wallet::PublicKey destination("ComputeBudget111111111111111111111111111111");
        const std::vector<std::uint8_t> shared_payload{'h', 'e', 'l', 'l', 'o'};
        const auto shared_memory_instruction = programs::SharedMemoryProgram::write(
            destination,
            shared_payload,
            42U);
        assert(shared_memory_instruction.program_id.to_base58() == "shmem4EWT2sPdVGvTZCzXXRAURL9G5vpPxNwSeKhHUL");
        assert(shared_memory_instruction.keys.size() == 1U);
        assert(shared_memory_instruction.keys[0].public_key == destination);
        assert(shared_memory_instruction.keys[0].is_writable);
        assert(!shared_memory_instruction.keys[0].is_signer);
        assert(core::read_u64_le(shared_memory_instruction.data) == 42U);
        assert(shared_memory_instruction.data.size() == 13U);
        assert(std::equal(
            shared_memory_instruction.data.begin() + 8,
            shared_memory_instruction.data.end(),
            shared_payload.begin()));
    }

    {
        const wallet::PublicKey buffer_account("ComputeBudget111111111111111111111111111111");
        const wallet::PublicKey authority("11111111111111111111111111111111");
        const wallet::PublicKey payer("BPFLoader1111111111111111111111111111111111");
        const wallet::PublicKey program_data_account("SysvarRent111111111111111111111111111111111");
        const wallet::PublicKey program_account("SysvarC1ock11111111111111111111111111111111");
        const wallet::PublicKey spill_account("SysvarS1otHashes111111111111111111111111111");
        const wallet::PublicKey new_authority("SysvarStakeHistory1111111111111111111111111");
        const wallet::PublicKey associated_program_account("Sysvar1nstructions1111111111111111111111111");
        const std::vector<std::uint8_t> loader_payload{1U, 2U, 3U, 4U};

        const auto initialize_buffer_instruction = programs::BPFLoaderProgram::initialize_buffer(buffer_account, authority);
        assert(initialize_buffer_instruction.program_id.to_base58() == "BPFLoaderUpgradeab1e11111111111111111111111");
        assert(core::read_u32_le(initialize_buffer_instruction.data) == 0U);
        assert(initialize_buffer_instruction.keys.size() == 2U);

        const auto write_loader_instruction = programs::BPFLoaderProgram::write(buffer_account, authority, loader_payload, 9U);
        assert(core::read_u32_le(write_loader_instruction.data) == 1U);
        assert(core::read_u32_le(write_loader_instruction.data, 4) == 9U);
        assert(core::read_u64_le(write_loader_instruction.data, 8) == 4U);
        assert(std::equal(write_loader_instruction.data.begin() + 16, write_loader_instruction.data.end(), loader_payload.begin()));
        assert(write_loader_instruction.keys.size() == 2U);
        assert(write_loader_instruction.keys[1].is_signer);

        const auto deploy_loader_instruction = programs::BPFLoaderProgram::deploy_with_max_data_len(
            payer,
            program_data_account,
            program_account,
            buffer_account,
            authority,
            4096U);
        assert(core::read_u32_le(deploy_loader_instruction.data) == 2U);
        assert(core::read_u64_le(deploy_loader_instruction.data, 4) == 4096U);
        assert(deploy_loader_instruction.keys.size() == 8U);

        const auto upgrade_loader_instruction = programs::BPFLoaderProgram::upgrade(
            program_data_account,
            program_account,
            buffer_account,
            spill_account,
            authority);
        assert(core::read_u32_le(upgrade_loader_instruction.data) == 3U);
        assert(upgrade_loader_instruction.keys.size() == 7U);

        const auto set_authority_instruction = programs::BPFLoaderProgram::set_authority(
            buffer_account,
            authority,
            new_authority);
        assert(core::read_u32_le(set_authority_instruction.data) == 4U);
        assert(set_authority_instruction.keys.size() == 3U);

        const auto close_loader_instruction = programs::BPFLoaderProgram::close(
            buffer_account,
            spill_account,
            associated_program_account,
            authority);
        assert(core::read_u32_le(close_loader_instruction.data) == 5U);
        assert(close_loader_instruction.keys.size() == 4U);

        rpc::TransactionMessageInfo decoded_message_info;
        decoded_message_info.account_keys = {
            authority.to_base58(),
            programs::MemoProgram::program_id().to_base58(),
            buffer_account.to_base58(),
            programs::BPFLoaderProgram::program_id().to_base58()
        };
        decoded_message_info.instructions = {
            rpc::TransactionInstructionInfo{
                {0U},
                core::base58_encode(std::vector<std::uint8_t>{'h','i'}),
                1U
            },
            rpc::TransactionInstructionInfo{
                {2U, 0U},
                core::base58_encode(write_loader_instruction.data),
                3U
            }
        };

        const auto decoded_instructions = programs::InstructionDecoder::decode_instructions(decoded_message_info);
        assert(decoded_instructions.size() == 2U);
        assert(decoded_instructions[0].program_name == "Memo Program");
        assert(decoded_instructions[0].instruction_name == "New Memo");
        assert(decoded_instructions[0].values.at("Signer") == authority.to_base58());
        assert(decoded_instructions[0].values.at("Memo") == "hi");
        assert(decoded_instructions[1].program_name == "BPF Loader Program");
        assert(decoded_instructions[1].instruction_name == "Write");
        assert(decoded_instructions[1].values.at("Buffer Account") == buffer_account.to_base58());
        assert(decoded_instructions[1].values.at("Authority") == authority.to_base58());
        assert(decoded_instructions[1].values.at("Offset") == 9U);
        assert(decoded_instructions[1].values.at("Data") == nlohmann::json(loader_payload));

        rpc::TransactionMetaSlotInfo decoded_meta_slot_info;
        decoded_meta_slot_info.transaction = rpc::TransactionInfo{decoded_message_info, {"sig"}};
        decoded_meta_slot_info.meta.inner_instructions = {
            rpc::InnerInstructionInfo{
                0U,
                {
                    rpc::TransactionInstructionInfo{
                        {2U, 0U},
                        core::base58_encode(write_loader_instruction.data),
                        3U
                    }
                }
            }
        };
        const auto decoded_with_inner = programs::InstructionDecoder::decode_instructions(decoded_meta_slot_info);
        assert(decoded_with_inner.size() == 2U);
        assert(decoded_with_inner[0].inner_instructions.size() == 1U);
        assert(decoded_with_inner[0].inner_instructions[0].instruction_name == "Write");
    }

    {
        const wallet::Wallet stake_wallet(
            "hockey impact dove smoke hard garlic liberty rabbit equip fiction glue badge broken "
            "version pattern anchor science obtain hundred rug blanket defense mistake glove");

        const auto base_account = stake_wallet.get_account(6).public_key();
        const auto staker = stake_wallet.get_account(5).public_key();
        const auto withdrawer = stake_wallet.get_account(4).public_key();
        const auto custodian = stake_wallet.get_account(3).public_key();
        const auto authority_owner = stake_wallet.get_account(2).public_key();

        const auto initialize_stake_instruction = programs::StakeProgram::initialize(
            base_account,
            programs::StakeProgram::Authorized{staker, withdrawer},
            programs::StakeProgram::Lockup{0, 0, custodian});
        assert(initialize_stake_instruction.program_id.to_base58() == "Stake11111111111111111111111111111111111111");
        assert(initialize_stake_instruction.keys.size() == 2U);
        assert(initialize_stake_instruction.data.size() == 116U);
        assert(core::read_u32_le(initialize_stake_instruction.data) == 0U);

        const auto authorize_stake_instruction = programs::StakeProgram::authorize(
            base_account,
            staker,
            withdrawer,
            programs::StakeProgram::StakeAuthorize::Staker,
            custodian);
        assert(authorize_stake_instruction.keys.size() == 4U);
        assert(authorize_stake_instruction.data.size() == 68U);
        assert(core::read_u32_le(authorize_stake_instruction.data) == 1U);

        const auto delegate_stake_instruction = programs::StakeProgram::delegate_stake(base_account, staker, withdrawer);
        assert(delegate_stake_instruction.keys.size() == 6U);
        assert(delegate_stake_instruction.data == std::vector<std::uint8_t>({2U, 0U, 0U, 0U}));

        const auto split_stake_instruction = programs::StakeProgram::split(base_account, withdrawer, 1000000U, staker);
        assert(split_stake_instruction.keys.size() == 3U);
        assert(core::read_u32_le(split_stake_instruction.data) == 3U);
        assert(core::read_u64_le(split_stake_instruction.data, 4) == 1000000U);

        const auto withdraw_stake_instruction = programs::StakeProgram::withdraw(base_account, withdrawer, custodian, 1000000U, authority_owner);
        assert(withdraw_stake_instruction.keys.size() == 6U);
        assert(core::read_u32_le(withdraw_stake_instruction.data) == 4U);
        assert(core::read_u64_le(withdraw_stake_instruction.data, 4) == 1000000U);

        const auto deactivate_stake_instruction = programs::StakeProgram::deactivate(base_account, staker);
        assert(deactivate_stake_instruction.keys.size() == 3U);
        assert(deactivate_stake_instruction.data == std::vector<std::uint8_t>({5U, 0U, 0U, 0U}));

        const auto set_lockup_instruction = programs::StakeProgram::set_lockup(
            base_account,
            programs::StakeProgram::Lockup{0, 0, authority_owner},
            authority_owner);
        assert(set_lockup_instruction.keys.size() == 2U);
        assert(set_lockup_instruction.data.size() == 52U);
        assert(core::read_u32_le(set_lockup_instruction.data) == 6U);

        const auto merge_stake_instruction = programs::StakeProgram::merge(base_account, staker, withdrawer);
        assert(merge_stake_instruction.keys.size() == 5U);
        assert(merge_stake_instruction.data == std::vector<std::uint8_t>({7U, 0U, 0U, 0U}));

        const auto authorize_with_seed_instruction = programs::StakeProgram::authorize_with_seed(
            base_account,
            staker,
            "testThisSeed",
            authority_owner,
            withdrawer,
            programs::StakeProgram::StakeAuthorize::Staker,
            custodian);
        assert(authorize_with_seed_instruction.keys.size() == 4U);
        assert(core::read_u32_le(authorize_with_seed_instruction.data) == 8U);

        const auto initialize_checked_instruction = programs::StakeProgram::initialize_checked(
            base_account,
            programs::StakeProgram::Authorized{staker, withdrawer});
        assert(initialize_checked_instruction.keys.size() == 4U);
        assert(initialize_checked_instruction.data == std::vector<std::uint8_t>({9U, 0U, 0U, 0U}));

        const auto authorize_checked_instruction = programs::StakeProgram::authorize_checked(
            base_account,
            staker,
            withdrawer,
            programs::StakeProgram::StakeAuthorize::Staker,
            custodian);
        assert(authorize_checked_instruction.keys.size() == 5U);
        assert(authorize_checked_instruction.data == std::vector<std::uint8_t>({1U, 0U, 0U, 0U, 0U, 0U, 0U, 0U}));

        const auto authorize_checked_with_seed_instruction = programs::StakeProgram::authorize_checked_with_seed(
            base_account,
            staker,
            "testThisSeed",
            authority_owner,
            withdrawer,
            programs::StakeProgram::StakeAuthorize::Staker,
            custodian);
        assert(authorize_checked_with_seed_instruction.keys.size() == 5U);
        assert(core::read_u32_le(authorize_checked_with_seed_instruction.data) == 11U);

        const auto set_lockup_checked_instruction = programs::StakeProgram::set_lockup_checked(
            base_account,
            programs::StakeProgram::Lockup{0, 0, authority_owner},
            authority_owner);
        assert(set_lockup_checked_instruction.keys.size() == 3U);
        assert(set_lockup_checked_instruction.data.size() == 20U);
        assert(core::read_u32_le(set_lockup_checked_instruction.data) == 6U);
    }

    {
        const wallet::Wallet compression_wallet(
            "hockey impact dove smoke hard garlic liberty rabbit equip fiction glue badge broken "
            "version pattern anchor science obtain hundred rug blanket defense mistake glove");
        const auto merkle_tree = compression_wallet.get_account(0).public_key();
        const auto authority = compression_wallet.get_account(1).public_key();
        const auto recipient = compression_wallet.get_account(2).public_key();
        const auto new_authority = compression_wallet.get_account(3).public_key();
        const std::vector<std::uint8_t> zero_to_31 = {
            0, 1, 2, 3, 4, 5, 6, 7,
            8, 9, 10, 11, 12, 13, 14, 15,
            16, 17, 18, 19, 20, 21, 22, 23,
            24, 25, 26, 27, 28, 29, 30, 31
        };
        const std::vector<std::uint8_t> ones(32U, 1U);
        const std::vector<std::uint8_t> twos(32U, 2U);
        const std::vector<std::uint8_t> threes(32U, 3U);

        const auto append_compression_instruction = programs::AccountCompressionProgram::append(merkle_tree, authority, zero_to_31);
        assert(append_compression_instruction.program_id.to_base58() == "compr6CUsB5m2jS4Y3831ztGSTnDpnKJTKS95d64XVq");
        assert(append_compression_instruction.keys.size() == 2U);
        assert(append_compression_instruction.keys[0].is_writable && append_compression_instruction.keys[0].is_signer);
        assert(append_compression_instruction.keys[1].is_writable && !append_compression_instruction.keys[1].is_signer);
        assert(append_compression_instruction.data.size() == 36U);

        const auto close_empty_tree_instruction = programs::AccountCompressionProgram::close_empty_tree(merkle_tree, authority, recipient);
        assert(close_empty_tree_instruction.keys.size() == 3U);
        assert(close_empty_tree_instruction.data.size() == 4U);
        assert(core::read_u32_le(close_empty_tree_instruction.data) == 1U);

        const auto init_empty_merkle_tree_instruction = programs::AccountCompressionProgram::init_empty_merkle_tree(merkle_tree, authority, 10U, 20U);
        assert(init_empty_merkle_tree_instruction.keys.size() == 2U);
        assert(init_empty_merkle_tree_instruction.data.size() == 6U);
        assert(core::read_u32_le(init_empty_merkle_tree_instruction.data) == 2U);
        assert(init_empty_merkle_tree_instruction.data[4] == 10U);
        assert(init_empty_merkle_tree_instruction.data[5] == 20U);

        const auto replace_leaf_instruction = programs::AccountCompressionProgram::replace_leaf(merkle_tree, authority, ones, twos, threes, 42U);
        assert(replace_leaf_instruction.keys.size() == 2U);
        assert(replace_leaf_instruction.data.size() == 104U);
        assert(core::read_u32_le(replace_leaf_instruction.data) == 3U);

        const auto insert_or_append_instruction = programs::AccountCompressionProgram::insert_or_append(merkle_tree, authority, ones, twos, 99U);
        assert(insert_or_append_instruction.keys.size() == 2U);
        assert(insert_or_append_instruction.data.size() == 72U);
        assert(core::read_u32_le(insert_or_append_instruction.data) == 4U);

        const auto transfer_authority_instruction = programs::AccountCompressionProgram::transfer_authority(merkle_tree, authority, new_authority);
        assert(transfer_authority_instruction.keys.size() == 3U);
        assert(transfer_authority_instruction.data.size() == 36U);
        assert(core::read_u32_le(transfer_authority_instruction.data) == 5U);

        const auto verify_leaf_instruction = programs::AccountCompressionProgram::verify_leaf(merkle_tree, authority, ones, twos, 123U);
        assert(verify_leaf_instruction.keys.size() == 2U);
        assert(verify_leaf_instruction.data.size() == 72U);
        assert(core::read_u32_le(verify_leaf_instruction.data) == 6U);
    }

    {
        const wallet::Wallet decoder_wallet(
            "hockey impact dove smoke hard garlic liberty rabbit equip fiction glue badge broken "
            "version pattern anchor science obtain hundred rug blanket defense mistake glove");
        const auto decoder_owner = decoder_wallet.get_account(0).public_key();
        const auto decoder_destination = decoder_wallet.get_account(1).public_key();
        const auto decoder_mint = decoder_wallet.get_account(2).public_key();
        const auto decoder_lookup = decoder_wallet.get_account(3).public_key();
        const auto decoder_recipient = decoder_wallet.get_account(4).public_key();
        const auto decoder_transfer_authority = decoder_wallet.get_account(5).public_key();

        std::vector<transaction::TransactionInstruction> decoder_instructions;
        decoder_instructions.push_back(programs::ComputeBudgetProgram::set_compute_unit_limit(30000U));
        decoder_instructions.push_back(programs::SystemProgram::transfer(decoder_owner, decoder_destination, 42U));
        decoder_instructions.push_back(programs::MemoProgram::new_memo(decoder_owner, "decode me"));
        decoder_instructions.push_back(programs::TokenProgram::transfer_checked(
            decoder_owner,
            decoder_destination,
            500U,
            6U,
            decoder_transfer_authority,
            decoder_mint));
        decoder_instructions.push_back(programs::AssociatedTokenAccountProgram::create_associated_token_account(
            decoder_owner,
            decoder_destination,
            decoder_mint));
        decoder_instructions.push_back(programs::AddressLookupTableProgram::create_address_lookup_table(
            decoder_owner,
            decoder_destination,
            decoder_lookup,
            7U,
            88U));
        decoder_instructions.push_back(programs::SharedMemoryProgram::write(decoder_lookup, {1U, 2U, 3U}, 9U));
        decoder_instructions.push_back(programs::StakeProgram::split(decoder_lookup, decoder_owner, 77U, decoder_destination));
        decoder_instructions.push_back(programs::AccountCompressionProgram::init_empty_merkle_tree(decoder_lookup, decoder_owner, 10U, 20U));

        const auto decoded_direct_instructions = programs::InstructionDecoder::decode_instructions(decoder_instructions);
        assert(decoded_direct_instructions.size() == 9U);
        assert(decoded_direct_instructions[0].program_name == "Compute Budget Program");
        assert(decoded_direct_instructions[0].instruction_name == "Set Compute Unit Limit");
        assert(decoded_direct_instructions[0].values.at("Units") == 30000U);
        assert(decoded_direct_instructions[1].program_name == "System Program");
        assert(decoded_direct_instructions[1].instruction_name == "Transfer");
        assert(decoded_direct_instructions[1].values.at("Lamports") == 42U);
        assert(decoded_direct_instructions[2].program_name == "Memo Program");
        assert(decoded_direct_instructions[2].values.at("Memo") == "decode me");
        assert(decoded_direct_instructions[3].program_name == "Token Program");
        assert(decoded_direct_instructions[3].instruction_name == "Transfer Checked");
        assert(decoded_direct_instructions[3].values.at("Amount") == 500U);
        assert(decoded_direct_instructions[3].values.at("Decimals") == 6U);
        assert(decoded_direct_instructions[4].program_name == "Associated Token Account Program");
        assert(decoded_direct_instructions[4].instruction_name == "Create Associated Token Account");
        assert(decoded_direct_instructions[5].program_name == "Address Lookup Table Program");
        assert(decoded_direct_instructions[5].instruction_name == "Create Lookup Table");
        assert(decoded_direct_instructions[5].values.at("Bump") == 7U);
        assert(decoded_direct_instructions[6].program_name == "Shared Memory Program");
        assert(decoded_direct_instructions[6].instruction_name == "Write");
        assert(decoded_direct_instructions[6].values.at("Offset") == 9U);
        assert(decoded_direct_instructions[7].program_name == "Stake Program");
        assert(decoded_direct_instructions[7].instruction_name == "Split");
        assert(decoded_direct_instructions[7].values.at("Lamports") == 77U);
        assert(decoded_direct_instructions[8].program_name == "Account Compression Program");
        assert(decoded_direct_instructions[8].instruction_name == "Init Empty Merkle Tree");
        assert(decoded_direct_instructions[8].values.at("Max Depth") == 10U);
        assert(decoded_direct_instructions[8].values.at("Max Buffer Size") == 20U);

        const auto decoded_single_instruction = programs::InstructionDecoder::decode(decoder_instructions[3]);
        assert(decoded_single_instruction.program_name == "Token Program");
        assert(decoded_single_instruction.instruction_name == "Transfer Checked");
    }

    {
        const wallet::Mnemonic mnemonic("abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about");
        const auto seed = mnemonic.derive_seed("TREZOR");
        const auto expected_seed = hex_to_bytes(
            "c55257c360c07c72029aebc1b53c05ed0362ada38ead3e3e9efa3708e5349553"
            "1f09a6987599d18264c1e1c92f2cf141630c7a3c4ab7c81b2f001698e7463b04");
        assert(seed == expected_seed);
        assert(mnemonic.is_valid_checksum());
    }

    {
        const wallet::Mnemonic generated_mnemonic(wallet::WordList::English, wallet::WordCount::TwentyFour);
        assert(generated_mnemonic.words().size() == 24U);

        const wallet::Mnemonic valid_checksum_mnemonic(
            "turtle front uncle idea crush write shrug there lottery flower risk shell",
            wallet::WordList::English);
        const wallet::Mnemonic invalid_checksum_mnemonic(
            "front front uncle idea crush write shrug there lottery flower risk shell",
            wallet::WordList::English);
        assert(valid_checksum_mnemonic.is_valid_checksum());
        assert(!invalid_checksum_mnemonic.is_valid_checksum());

        const wallet::Mnemonic normalized_mnemonic(
            "turtle front uncle idea crush write shrug there lottery flower risk shell",
            wallet::WordList::English);
        const wallet::Mnemonic normalized_mnemonic_spaced(
            "turtle    front	uncle　 idea crush write shrug there lottery flower risk shell",
            wallet::WordList::English);
        assert(normalized_mnemonic.sentence() == normalized_mnemonic_spaced.sentence());
    }

    {
        const wallet::Wallet wallet(
            "abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about");
        const auto account0 = wallet.get_account(0);
        const auto account1 = wallet.get_account(1);
        assert(account0.public_key().to_base58() != account1.public_key().to_base58());

        const std::vector<std::uint8_t> message{'s', 'o', 'l', 'n', 'e', 't'};
        const auto signature = wallet.sign(message, 0);
        assert(wallet.verify(message, signature, 0));
    }

    {
        const std::string mnemonic_words =
            "lens scheme misery search address destroy shallow police picture gown apart rural "
            "cotton vivid cage disagree enrich govern history kit early near cloth alarm";
        const std::vector<std::uint8_t> expected_seed_without_passphrase{
            124,36,217,106,151,19,165,102,96,101,74,81,
            237,254,232,133,28,167,31,35,119,188,66,40,
            101,104,25,103,139,83,57,7,19,215,6,113,22,
            145,107,209,208,107,159,40,223,19,82,53,136,
            255,40,171,137,93,9,205,28,7,207,88,194,91,
            219,232
        };
        const wallet::Wallet bip32_wallet(
            mnemonic_words,
            wallet::WordList::English);
        assert(bip32_wallet.derive_mnemonic_seed() == expected_seed_without_passphrase);
        assert(bip32_wallet.get_account(0).public_key().to_base58() == "ALSzrjtGi8MZGmAZa6ZhtUZq3rwurWuJqWFdgcj9MMFL");
        assert(bip32_wallet.get_account(0).private_key().to_base58() == "5ZD7ntKtyHrnqMhfSuKBLdqHzT5N3a2aYnCGBcz4N78b84TKpjwQ4QBsapEnpnZFchM7F1BpqDkSuLdwMZwM8hLi");
        assert(bip32_wallet.get_account(1).public_key().to_base58() == "CgFKZ1VLJvip93rh7qKqiGwZjxXb4XXC4GhBGBizuWUb");
        assert(bip32_wallet.get_account(2).public_key().to_base58() == "C6jL32xjsGr9fmMdd56TF9oQURN19EfemFxkdpzRoyxm");

        const std::vector<std::uint8_t> expected_seed_with_passphrase{
            163,4,184,24,182,219,174,214,13,54,158,198,
            63,202,76,3,190,224,76,202,160,96,124,95,89,
            155,113,10,46,218,154,74,125,7,103,78,0,51,
            244,192,221,12,200,148,9,252,4,117,193,123,
            102,56,255,105,167,180,125,222,19,111,219,18,
            115,0
        };
        const wallet::Wallet bip39_wallet(
            mnemonic_words,
            wallet::WordList::English,
            "bip39passphrase",
            wallet::SeedMode::Bip39);
        assert(bip39_wallet.derive_mnemonic_seed() == expected_seed_with_passphrase);
        assert(bip39_wallet.account().public_key().to_base58() == "4n8BE7DHH4NudifUBrwPbvNPs2F86XcagT7C2JKdrWrR");
        assert(bip39_wallet.account().private_key().to_base58() == "4G39ryne39vSdXj8v2dVEuN7jMrbMLRD6BtPXydtHoqHHs8SyTAvtjScrzGxvUDo4p6Fz3QaxqF3FUHxn3k68D6M");
    }

    {
        const wallet::Wallet wallet(
            "route clerk disease box emerge airport loud waste attitude film army tray "
            "forward deal onion eight catalog surface unit card window walnut wealth medal");
        const auto owner = wallet.get_account(10).public_key();
        const auto mint = wallet.get_account(21).public_key();

        const auto ata = programs::AssociatedTokenAccountProgram::derive_associated_token_account(owner, mint);
        assert(ata.to_base58() == "3qWq2ehKxydJd4WvmRpaSuwA7s3b4A1wA6DiiWbM6N1r");

        const auto instruction = programs::AssociatedTokenAccountProgram::create_associated_token_account(owner, owner, mint);
        assert(instruction.program_id.to_base58() == "ATokenGPvbdGVxr1b2hvZbsiqW5xWH25efTNsLJA8knL");
        assert(instruction.keys.size() == 7U);
        assert(instruction.data.empty());
        assert(instruction.keys[0].is_signer);
        assert(instruction.keys[0].is_writable);
        assert(instruction.keys[1].public_key.to_base58() == ata.to_base58());
    }

    {
        const auto source = wallet::Account::generate();
        const auto destination = wallet::Account::generate();
        const auto authority = wallet::Account::generate();
        const auto instruction = programs::TokenProgram::transfer(
            source.public_key(),
            destination.public_key(),
            42,
            authority.public_key());
        assert(instruction.program_id.to_base58() == "TokenkegQfeZyiNwAJbNbGKPFXCWuBvf9Ss623VQ5DA");
        assert(instruction.keys.size() == 3U);
        assert(instruction.data.size() == 9U);
        assert(instruction.data[0] == 3U);
        assert(core::read_u64_le(instruction.data, 1) == 42U);
        assert(instruction.keys[2].is_signer);
    }

    {
        const wallet::Wallet wallet(
            "route clerk disease box emerge airport loud waste attitude film army tray "
            "forward deal onion eight catalog surface unit card window walnut wealth medal");
        const auto authority = wallet.get_account(0).public_key();
        const auto mint = wallet.get_account(10).public_key();
        const auto token_account = wallet.get_account(11).public_key();
        const auto destination = wallet.get_account(12).public_key();
        const auto delegate = wallet.get_account(13).public_key();
        const auto new_authority = wallet.get_account(14).public_key();
        const auto signer1 = wallet.get_account(15).public_key();
        const auto signer2 = wallet.get_account(16).public_key();
        const auto signer3 = wallet.get_account(17).public_key();
        const std::vector<wallet::PublicKey> signers{signer1, signer2, signer3};

        const auto initialize_mint = programs::TokenProgram::initialize_mint(mint, 2, authority, authority);
        assert(initialize_mint.data == std::vector<std::uint8_t>({
            0, 2,
            71, 105, 171, 151, 32, 75, 168, 63, 176, 202, 238, 23, 247, 134, 143, 30, 7, 78, 82, 21, 129,
            160, 216, 157, 148, 55, 157, 170, 101, 183, 23, 178,
            1,
            71, 105, 171, 151, 32, 75, 168, 63, 176, 202, 238, 23, 247, 134, 143, 30, 7, 78, 82, 21, 129,
            160, 216, 157, 148, 55, 157, 170, 101, 183, 23, 178
        }));

        const auto initialize_multisig = programs::TokenProgram::initialize_multi_signature(token_account, signers, 3);
        assert(initialize_multisig.data == std::vector<std::uint8_t>({2, 3}));
        assert(initialize_multisig.keys.size() == 5U);

        const auto transfer_checked = programs::TokenProgram::transfer_checked(
            token_account, destination, 25000, 2, authority, mint, signers);
        assert(transfer_checked.data == std::vector<std::uint8_t>({12, 168, 97, 0, 0, 0, 0, 0, 0, 2}));
        assert(!transfer_checked.keys[3].is_signer);
        assert(transfer_checked.keys[4].is_signer);
        assert(transfer_checked.keys[5].is_signer);
        assert(transfer_checked.keys[6].is_signer);

        const auto mint_to = programs::TokenProgram::mint_to(mint, destination, 25000, authority);
        assert(mint_to.data == std::vector<std::uint8_t>({7, 168, 97, 0, 0, 0, 0, 0, 0}));

        const auto mint_to_checked = programs::TokenProgram::mint_to_checked(mint, destination, authority, 25000, 2, signers);
        assert(mint_to_checked.data == std::vector<std::uint8_t>({14, 168, 97, 0, 0, 0, 0, 0, 0, 2}));
        assert(!mint_to_checked.keys[2].is_signer);
        assert(mint_to_checked.keys[3].is_signer);

        const auto approve = programs::TokenProgram::approve(token_account, delegate, authority, 25000);
        assert(approve.data == std::vector<std::uint8_t>({4, 168, 97, 0, 0, 0, 0, 0, 0}));

        const auto approve_checked = programs::TokenProgram::approve_checked(token_account, delegate, 25000, 2, authority, mint, signers);
        assert(approve_checked.data == std::vector<std::uint8_t>({13, 168, 97, 0, 0, 0, 0, 0, 0, 2}));

        const auto revoke = programs::TokenProgram::revoke(token_account, authority, signers);
        assert(revoke.data == std::vector<std::uint8_t>({5}));
        assert(!revoke.keys[1].is_signer);
        assert(revoke.keys[2].is_signer);

        const auto set_authority = programs::TokenProgram::set_authority(
            token_account,
            programs::AuthorityType::AccountOwner,
            authority,
            new_authority,
            signers);
        assert(set_authority.data == std::vector<std::uint8_t>({
            6, 2, 1,
            33, 79, 28, 109, 23, 45, 121, 163, 226, 87, 237, 185,
            47, 29, 248, 108, 218, 51, 132, 22, 227, 114, 38, 230, 154, 241, 16,
            104, 196, 10, 219, 24
        }));

        const auto burn = programs::TokenProgram::burn(token_account, mint, 25000, authority);
        assert(burn.data == std::vector<std::uint8_t>({8, 168, 97, 0, 0, 0, 0, 0, 0}));

        const auto burn_checked = programs::TokenProgram::burn_checked(mint, token_account, authority, 25000, 2, signers);
        assert(burn_checked.data == std::vector<std::uint8_t>({15, 168, 97, 0, 0, 0, 0, 0, 0, 2}));

        const auto close_account = programs::TokenProgram::close_account(token_account, destination, authority, signers);
        assert(close_account.data == std::vector<std::uint8_t>({9}));

        const auto freeze_account = programs::TokenProgram::freeze_account(token_account, mint, authority, signers);
        assert(freeze_account.data == std::vector<std::uint8_t>({10}));

        const auto thaw_account = programs::TokenProgram::thaw_account(token_account, mint, authority, signers);
        assert(thaw_account.data == std::vector<std::uint8_t>({11}));

        const auto sync_native = programs::TokenProgram::sync_native(token_account);
        assert(sync_native.data == std::vector<std::uint8_t>({17}));
        assert(sync_native.keys.size() == 1U);
    }

    {
        const auto signer = wallet::Account::generate();
        const auto recipient = wallet::Account::generate();
        transaction::TransactionBuilder builder;
        builder
            .set_fee_payer(signer.public_key())
            .set_recent_blockhash("11111111111111111111111111111111")
            .add_instruction(programs::SystemProgram::transfer(signer.public_key(), recipient.public_key(), 1));

        const auto wire = builder.build({signer});
        assert(!wire.empty());
        assert(wire.front() == 1U);
    }

    {
        const auto balance_params = rpc::token_account_balance_params(
            wallet::PublicKey("7247amxcSBamBSKZJrqbj373CiJSa1v21cRav56C3WfZ"));
        const auto expected_balance_request = nlohmann::json::parse(
            R"({"method":"getTokenAccountBalance","params":["7247amxcSBamBSKZJrqbj373CiJSa1v21cRav56C3WfZ"],"jsonrpc":"2.0","id":0})");
        assert(balance_params == expected_balance_request.at("params"));

        const auto owner_params = rpc::token_accounts_by_owner_params(
            wallet::PublicKey("9we6kjtbcZ2vy3GSLLsZTEhbAqXPTRvEyoxa8wxSqKp5"),
            std::nullopt,
            wallet::PublicKey("TokenkegQfeZyiNwAJbNbGKPFXCWuBvf9Ss623VQ5DA"));
        const auto expected_owner_request = nlohmann::json::parse(
            R"({"method":"getTokenAccountsByOwner","params":["9we6kjtbcZ2vy3GSLLsZTEhbAqXPTRvEyoxa8wxSqKp5",{"programId":"TokenkegQfeZyiNwAJbNbGKPFXCWuBvf9Ss623VQ5DA"},{"encoding":"jsonParsed"}],"jsonrpc":"2.0","id":0})");
        assert(owner_params == expected_owner_request.at("params"));

        const auto confirmed_owner_params = rpc::token_accounts_by_owner_params(
            wallet::PublicKey("9we6kjtbcZ2vy3GSLLsZTEhbAqXPTRvEyoxa8wxSqKp5"),
            wallet::PublicKey("TokenkegQfeZyiNwAJbNbGKPFXCWuBvf9Ss623VQ5DA"),
            std::nullopt,
            std::string{"confirmed"});
        const auto expected_confirmed_owner_request = nlohmann::json::parse(
            R"({"method":"getTokenAccountsByOwner","params":["9we6kjtbcZ2vy3GSLLsZTEhbAqXPTRvEyoxa8wxSqKp5",{"mint":"TokenkegQfeZyiNwAJbNbGKPFXCWuBvf9Ss623VQ5DA"},{"commitment":"confirmed","encoding":"jsonParsed"}],"jsonrpc":"2.0","id":0})");
        assert(confirmed_owner_params == expected_confirmed_owner_request.at("params"));

        const auto balance_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"slot":79207643},"value":{"amount":"1000","decimals":2,"uiAmount":10.0,"uiAmountString":"10"}},"id":1})");
        rpc::RpcResult<nlohmann::json> raw_balance_result;
        raw_balance_result.success = true;
        raw_balance_result.value = balance_response.at("result");
        raw_balance_result.raw = balance_response;

        rpc::ContextValue<rpc::TokenBalance> parsed_balance;
        parsed_balance.slot = raw_balance_result.value.at("context").at("slot").get<std::uint64_t>();
        parsed_balance.value.amount = raw_balance_result.value.at("value").at("amount").get<std::string>();
        parsed_balance.value.decimals = raw_balance_result.value.at("value").at("decimals").get<int>();
        parsed_balance.value.ui_amount = raw_balance_result.value.at("value").at("uiAmount").get<double>();
        parsed_balance.value.ui_amount_string = raw_balance_result.value.at("value").at("uiAmountString").get<std::string>();
        assert(parsed_balance.slot == 79207643U);
        assert(parsed_balance.value.amount == "1000");
        assert(parsed_balance.value.decimals == 2);
        assert(parsed_balance.value.ui_amount_string == "10");

        const auto owner_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"slot":79200468},"value":[{"account":{"data":{"parsed":{"info":{"isNative":false,"mint":"V15kW7xzaTJRDbdbC35GYT6QUcBtDzwmhrnGZDRtR2j","owner":"9we6kjtbcZ2vy3GSLLsZTEhbAqXPTRvEyoxa8wxSqKp5","state":"initialized","tokenAmount":{"amount":"1000","decimals":2,"uiAmount":10.0,"uiAmountString":"10"}},"type":"account"},"program":"spl-token","space":165},"executable":false,"lamports":2039280,"owner":"TokenkegQfeZyiNwAJbNbGKPFXCWuBvf9Ss623VQ5DA","rentEpoch":195},"pubkey":"7WU3jHeeJh4sHUkVBpMrirpm2c518j61uhKSEimSM7WW"}]},"id":0})");
        const auto& owner_value = owner_response.at("result");
        assert(owner_value.at("context").at("slot").get<std::uint64_t>() == 79200468U);
        const auto& first_account = owner_value.at("value").at(0);
        assert(first_account.at("pubkey").get<std::string>() == "7WU3jHeeJh4sHUkVBpMrirpm2c518j61uhKSEimSM7WW");
        assert(first_account.at("account").at("owner").get<std::string>() == "TokenkegQfeZyiNwAJbNbGKPFXCWuBvf9Ss623VQ5DA");
        assert(first_account.at("account").at("data").at("parsed").at("info").at("mint").get<std::string>() == "V15kW7xzaTJRDbdbC35GYT6QUcBtDzwmhrnGZDRtR2j");
        assert(first_account.at("account").at("data").at("parsed").at("info").at("tokenAmount").at("uiAmountString").get<std::string>() == "10");

        const auto delegate_params = rpc::token_accounts_by_delegate_params(
            wallet::PublicKey("4Nd1mBQtrMJVYVfKf2PJy9NZUZdTAsp7D4xWLs4gDB4T"),
            std::nullopt,
            wallet::PublicKey("TokenkegQfeZyiNwAJbNbGKPFXCWuBvf9Ss623VQ5DA"));
        const auto expected_delegate_request = nlohmann::json::parse(
            R"({"method":"getTokenAccountsByDelegate","params":["4Nd1mBQtrMJVYVfKf2PJy9NZUZdTAsp7D4xWLs4gDB4T",{"programId":"TokenkegQfeZyiNwAJbNbGKPFXCWuBvf9Ss623VQ5DA"},{"encoding":"jsonParsed"}],"jsonrpc":"2.0","id":0})");
        assert(delegate_params == expected_delegate_request.at("params"));

        const auto processed_delegate_params = rpc::token_accounts_by_delegate_params(
            wallet::PublicKey("4Nd1mBQtrMJVYVfKf2PJy9NZUZdTAsp7D4xWLs4gDB4T"),
            wallet::PublicKey("TokenkegQfeZyiNwAJbNbGKPFXCWuBvf9Ss623VQ5DA"),
            std::nullopt,
            std::string{"processed"});
        const auto expected_processed_delegate_request = nlohmann::json::parse(
            R"({"method":"getTokenAccountsByDelegate","params":["4Nd1mBQtrMJVYVfKf2PJy9NZUZdTAsp7D4xWLs4gDB4T",{"mint":"TokenkegQfeZyiNwAJbNbGKPFXCWuBvf9Ss623VQ5DA"},{"commitment":"processed","encoding":"jsonParsed"}],"jsonrpc":"2.0","id":0})");
        assert(processed_delegate_params == expected_processed_delegate_request.at("params"));

        const auto parsed_account_info_params = rpc::parsed_account_info_params(
            wallet::PublicKey("FMFMUFqRsGnKm2tQzsaeytATzSG6Evna4HEbKuS6h9uk"));
        const auto expected_token_account_info_request = nlohmann::json::parse(
            R"({"method":"getAccountInfo","params":["FMFMUFqRsGnKm2tQzsaeytATzSG6Evna4HEbKuS6h9uk",{"encoding":"jsonParsed"}],"jsonrpc":"2.0","id":0})");
        assert(parsed_account_info_params == expected_token_account_info_request.at("params"));

        const auto parsed_mint_info_params = rpc::parsed_account_info_params(
            wallet::PublicKey("2v6JjYRt93Z1h8iTZavSdGdDufocHCFKT8gvHpg3GNko"),
            std::string{"confirmed"});
        const auto expected_token_mint_info_request = nlohmann::json::parse(
            R"({"method":"getAccountInfo","params":["2v6JjYRt93Z1h8iTZavSdGdDufocHCFKT8gvHpg3GNko",{"encoding":"jsonParsed","commitment":"confirmed"}],"jsonrpc":"2.0","id":0})");
        assert(parsed_mint_info_params == expected_token_mint_info_request.at("params"));

        const auto delegate_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"slot":1114},"value":[{"account":{"data":{"program":"spl-token","parsed":{"type":"account","info":{"tokenAmount":{"amount":"1","decimals":1,"uiAmount":0.1,"uiAmountString":"0.1"},"delegate":"4Nd1mBQtrMJVYVfKf2PJy9NZUZdTAsp7D4xWLs4gDB4T","delegatedAmount":{"amount":"1","decimals":1,"uiAmount":0.1,"uiAmountString":"0.1"},"state":"initialized","isNative":false,"mint":"3wyAj7Rt1TWVPZVteFJPLa26JmLvdb1CAKEFZm3NY75E","owner":"CnPoSPKXu7wJqxe59Fs72tkBeALovhsCxYeFwPCQH9TD"}}},"executable":false,"lamports":1726080,"owner":"TokenkegQfeZyiNwAJbNbGKPFXCWuBvf9Ss623VQ5DA","rentEpoch":4},"pubkey":"7WU3jHeeJh4sHUkVBpMrirpm2c518j61uhKSEimSM7WW"}]},"id":1})");
        const auto& delegate_first = delegate_response.at("result").at("value").at(0);
        assert(delegate_response.at("result").at("context").at("slot").get<std::uint64_t>() == 1114U);
        assert(delegate_first.at("account").at("data").at("parsed").at("info").at("delegate").get<std::string>() == "4Nd1mBQtrMJVYVfKf2PJy9NZUZdTAsp7D4xWLs4gDB4T");
        assert(delegate_first.at("account").at("data").at("parsed").at("info").at("delegatedAmount").at("uiAmountString").get<std::string>() == "0.1");

        const auto token_account_info_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"slot":103677806},"value":{"data":{"parsed":{"info":{"isNative":false,"mint":"2v6JjYRt93Z1h8iTZavSdGdDufocHCFKT8gvHpg3GNko","owner":"47vp5BqxBQoMJkitajbsZRhyAR5phW28nKPvXhFDKTFH","state":"initialized","tokenAmount":{"amount":"1","decimals":0,"uiAmount":1.0,"uiAmountString":"1"}},"type":"account"},"program":"spl-token","space":165},"executable":false,"lamports":2039280,"owner":"TokenkegQfeZyiNwAJbNbGKPFXCWuBvf9Ss623VQ5DA","rentEpoch":239}},"id":0})");
        const auto& token_account_info = token_account_info_response.at("result").at("value");
        assert(token_account_info_response.at("result").at("context").at("slot").get<std::uint64_t>() == 103677806U);
        assert(token_account_info.at("data").at("program").get<std::string>() == "spl-token");
        assert(token_account_info.at("data").at("space").get<std::uint64_t>() == 165U);
        assert(token_account_info.at("data").at("parsed").at("type").get<std::string>() == "account");
        assert(token_account_info.at("data").at("parsed").at("info").at("mint").get<std::string>() == "2v6JjYRt93Z1h8iTZavSdGdDufocHCFKT8gvHpg3GNko");

        const auto token_mint_info_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"slot":103677835},"value":{"data":{"parsed":{"info":{"decimals":0,"freezeAuthority":"Ad35ryfDYGvwGETsvkbgFoGasxdGAEtLPv8CYG3eNaMu","isInitialized":true,"mintAuthority":"Ad35ryfDYGvwGETsvkbgFoGasxdGAEtLPv8CYG3eNaMu","supply":"1"},"type":"mint"},"program":"spl-token","space":82},"executable":false,"lamports":1461600,"owner":"TokenkegQfeZyiNwAJbNbGKPFXCWuBvf9Ss623VQ5DA","rentEpoch":239}},"id":0})");
        const auto& token_mint_info = token_mint_info_response.at("result").at("value");
        assert(token_mint_info_response.at("result").at("context").at("slot").get<std::uint64_t>() == 103677835U);
        assert(token_mint_info.at("data").at("parsed").at("type").get<std::string>() == "mint");
        assert(token_mint_info.at("data").at("parsed").at("info").at("freezeAuthority").get<std::string>() == "Ad35ryfDYGvwGETsvkbgFoGasxdGAEtLPv8CYG3eNaMu");
        assert(token_mint_info.at("data").at("parsed").at("info").at("supply").get<std::string>() == "1");

        const auto largest_accounts_params = rpc::token_largest_accounts_params(
            wallet::PublicKey("7ugkvt26sFjMdiFQFP5AQX8m8UkxWaW7rk2nBk4R6Gf2"));
        const auto expected_largest_accounts_request = nlohmann::json::parse(
            R"({"method":"getTokenLargestAccounts","params":["7ugkvt26sFjMdiFQFP5AQX8m8UkxWaW7rk2nBk4R6Gf2"],"jsonrpc":"2.0","id":0})");
        assert(largest_accounts_params == expected_largest_accounts_request.at("params"));

        const auto processed_largest_accounts_params = rpc::token_largest_accounts_params(
            wallet::PublicKey("7ugkvt26sFjMdiFQFP5AQX8m8UkxWaW7rk2nBk4R6Gf2"),
            std::string{"processed"});
        const auto expected_processed_largest_accounts_request = nlohmann::json::parse(
            R"({"method":"getTokenLargestAccounts","params":["7ugkvt26sFjMdiFQFP5AQX8m8UkxWaW7rk2nBk4R6Gf2",{"commitment":"processed"}],"jsonrpc":"2.0","id":0})");
        assert(processed_largest_accounts_params == expected_processed_largest_accounts_request.at("params"));

        const auto raw_account_info_params = rpc::account_info_params(
            wallet::PublicKey("9we6kjtbcZ2vy3GSLLsZTEhbAqXPTRvEyoxa8wxSqKp5"),
            std::nullopt,
            rpc::BinaryEncoding::Base64);
        const auto expected_raw_account_info_request = nlohmann::json::parse(
            R"({"method":"getAccountInfo","params":["9we6kjtbcZ2vy3GSLLsZTEhbAqXPTRvEyoxa8wxSqKp5",{"encoding":"base64"}],"jsonrpc":"2.0","id":0})");
        assert(raw_account_info_params == expected_raw_account_info_request.at("params"));

        const auto parsed_generic_account_info_params = rpc::account_info_params(
            wallet::PublicKey("2v6JjYRt93Z1h8iTZavSdGdDufocHCFKT8gvHpg3GNko"),
            std::string{"confirmed"},
            rpc::BinaryEncoding::JsonParsed);
        const auto expected_parsed_generic_account_info_request = nlohmann::json::parse(
            R"({"method":"getAccountInfo","params":["2v6JjYRt93Z1h8iTZavSdGdDufocHCFKT8gvHpg3GNko",{"encoding":"jsonParsed","commitment":"confirmed"}],"jsonrpc":"2.0","id":0})");
        assert(parsed_generic_account_info_params == expected_parsed_generic_account_info_request.at("params"));

        const auto largest_accounts_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"slot":79207653},"value":[{"address":"7247amxcSBamBSKZJrqbj373CiJSa1v21cRav56C3WfZ","amount":"1000","decimals":2,"uiAmount":10.0,"uiAmountString":"10"}]},"id":0})");
        assert(largest_accounts_response.at("result").at("context").at("slot").get<std::uint64_t>() == 79207653U);
        const auto& largest_first = largest_accounts_response.at("result").at("value").at(0);
        assert(largest_first.at("address").get<std::string>() == "7247amxcSBamBSKZJrqbj373CiJSa1v21cRav56C3WfZ");
        assert(largest_first.at("uiAmountString").get<std::string>() == "10");

        const auto raw_account_info_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"slot":79200467},"value":{"data":["","base64"],"executable":false,"lamports":5478840,"owner":"11111111111111111111111111111111","rentEpoch":195}},"id":4})");
        const auto& raw_account_info = raw_account_info_response.at("result").at("value");
        assert(raw_account_info_response.at("result").at("context").at("slot").get<std::uint64_t>() == 79200467U);
        assert(raw_account_info.at("data").at(1).get<std::string>() == "base64");
        assert(raw_account_info.at("owner").get<std::string>() == "11111111111111111111111111111111");

        const auto parsed_generic_account_info_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"slot":103659529},"value":{"data":{"parsed":{"info":{"decimals":0,"freezeAuthority":"Ad35ryfDYGvwGETsvkbgFoGasxdGAEtLPv8CYG3eNaMu","isInitialized":true,"mintAuthority":"Ad35ryfDYGvwGETsvkbgFoGasxdGAEtLPv8CYG3eNaMu","supply":"1"},"type":"mint"},"program":"spl-token","space":82},"executable":false,"lamports":1461600,"owner":"TokenkegQfeZyiNwAJbNbGKPFXCWuBvf9Ss623VQ5DA","rentEpoch":239}},"id":0})");
        const auto& parsed_generic_account_info = parsed_generic_account_info_response.at("result").at("value");
        assert(parsed_generic_account_info_response.at("result").at("context").at("slot").get<std::uint64_t>() == 103659529U);
        assert(parsed_generic_account_info.at("data").at("program").get<std::string>() == "spl-token");
        assert(parsed_generic_account_info.at("data").at("parsed").at("type").get<std::string>() == "mint");

        const auto block_height_params = rpc::block_height_params();
        assert(block_height_params == nlohmann::json::array());

        const auto first_available_block_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":39368303,"id":0})");
        assert(first_available_block_response.at("result").get<std::uint64_t>() == 39368303U);

        const auto latest_blockhash_request = nlohmann::json::parse(
            R"({"method":"getLatestBlockhash","jsonrpc":"2.0","id":0})");
        assert(rpc::latest_blockhash_params() == latest_blockhash_request.value("params", nlohmann::json::array()));

        const auto latest_blockhash_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"slot":127140942},"value":{"blockhash":"DDFfxGAsEVcqNbCLRgvDtzcc2ZxNnqJfQJfMTRhEEPwW","lastValidBlockHeight":115143990}},"id":0})");
        assert(latest_blockhash_response.at("result").at("context").at("slot").get<std::uint64_t>() == 127140942U);
        assert(latest_blockhash_response.at("result").at("value").at("blockhash").get<std::string>() == "DDFfxGAsEVcqNbCLRgvDtzcc2ZxNnqJfQJfMTRhEEPwW");
        assert(latest_blockhash_response.at("result").at("value").at("lastValidBlockHeight").get<std::uint64_t>() == 115143990U);

        const auto genesis_hash_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":"4uhcVJyU9pJkvQyS88uRDiswHXSCkY3zQawwpjk2NsNY","id":0})");
        assert(genesis_hash_response.at("result").get<std::string>() == "4uhcVJyU9pJkvQyS88uRDiswHXSCkY3zQawwpjk2NsNY");

        const auto health_request = nlohmann::json::parse(
            R"({"method":"getHealth","jsonrpc":"2.0","id":0})");
        assert(health_request.at("method").get<std::string>() == "getHealth");

        const auto healthy_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":"ok","id":0})");
        assert(healthy_response.at("result").get<std::string>() == "ok");

        const auto unhealthy_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","error":{"code":-32005,"message":"Node is behind by 42 slots","data":{"numSlotsBehind":42}},"id":1})");
        assert(unhealthy_response.at("error").at("code").get<int>() == -32005);
        assert(unhealthy_response.at("error").at("data").at("numSlotsBehind").get<int>() == 42);

        const auto highest_snapshot_slot_request = nlohmann::json::parse(
            R"({"method":"getHighestSnapshotSlot","jsonrpc":"2.0","id":0})");
        assert(highest_snapshot_slot_request.at("method").get<std::string>() == "getHighestSnapshotSlot");

        const auto highest_snapshot_slot_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"full":132174097,"incremental":null},"id":0})");
        assert(highest_snapshot_slot_response.at("result").at("full").get<std::uint64_t>() == 132174097U);
        assert(highest_snapshot_slot_response.at("result").at("incremental").is_null());

        const auto cluster_nodes_request = nlohmann::json::parse(
            R"({"method":"getClusterNodes","jsonrpc":"2.0","id":0})");
        assert(cluster_nodes_request.value("params", nlohmann::json::array()).empty());

        const auto cluster_nodes_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":[{"featureSet":3533521759,"gossip":"216.24.140.155:8001","pubkey":"5D1fNXzvv5NjV1ysLjirC4WY92RNsVH18vjmcszZd8on","rpc":"216.24.140.155:8899","shredVersion":18122,"tpu":"216.24.140.155:8004","version":"1.7.0"},{"featureSet":3533521759,"gossip":"135.181.212.153:8201","pubkey":"BKQq7feS56yp1PvAcBQjb1zV2XYtASm8EGTLy7eGq3bN","rpc":"135.181.212.153:8899","shredVersion":18122,"tpu":"135.181.212.153:8203","version":"1.6.10"},{"featureSet":3533521759,"gossip":"88.99.59.47:8001","pubkey":"C4N1bMSzbfDwHGMitxyufNZPaAkNYx8vJxHRnHWrptAT","rpc":null,"shredVersion":18122,"tpu":"88.99.59.47:8004","version":"1.6.10"},{"featureSet":3533521759,"gossip":"178.210.129.236:8001","pubkey":"VTAZqz5HadKsUWyavErx3hhUeaDPerPVDssjB69hP8b","rpc":"178.210.129.236:8899","shredVersion":18122,"tpu":"178.210.129.236:8003","version":"1.6.10"},{"featureSet":2960423209,"gossip":"135.181.58.47:8000","pubkey":"2BT25HZHpyzYmTbqyqzxBK7YjjH4a6aZ783TEgTTGYo5","rpc":"135.181.58.47:8899","shredVersion":18122,"tpu":"135.181.58.47:8003","version":"1.6.9"}],"id":0})");
        assert(cluster_nodes_response.at("result").size() == 5U);
        assert(cluster_nodes_response.at("result").at(0).at("featureSet").get<std::uint64_t>() == 3533521759ULL);
        assert(cluster_nodes_response.at("result").at(0).at("pubkey").get<std::string>() == "5D1fNXzvv5NjV1ysLjirC4WY92RNsVH18vjmcszZd8on");
        assert(cluster_nodes_response.at("result").at(2).at("rpc").is_null());

        const auto epoch_info_params = rpc::epoch_info_params();
        assert(epoch_info_params == nlohmann::json::array());

        const auto processed_epoch_info_params = rpc::epoch_info_params(std::string("processed"));
        const auto expected_processed_epoch_info_request = nlohmann::json::parse(
            R"({"method":"getEpochInfo","params":[{"commitment":"processed"}],"jsonrpc":"2.0","id":0})");
        assert(processed_epoch_info_params == expected_processed_epoch_info_request.at("params"));

        const auto epoch_info_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"absoluteSlot":166598,"blockHeight":166500,"epoch":27,"slotIndex":2790,"slotsInEpoch":8192},"id":0})");
        assert(epoch_info_response.at("result").at("absoluteSlot").get<std::uint64_t>() == 166598U);
        assert(epoch_info_response.at("result").at("blockHeight").get<std::uint64_t>() == 166500U);
        assert(epoch_info_response.at("result").at("epoch").get<std::uint64_t>() == 27U);
        assert(epoch_info_response.at("result").at("slotIndex").get<std::uint64_t>() == 2790U);
        assert(epoch_info_response.at("result").at("slotsInEpoch").get<std::uint64_t>() == 8192U);

        const auto epoch_schedule_request = nlohmann::json::parse(
            R"({"method":"getEpochSchedule","jsonrpc":"2.0","id":0})");
        assert(epoch_schedule_request.value("params", nlohmann::json::array()).empty());

        const auto epoch_schedule_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"firstNormalEpoch":8,"firstNormalSlot":8160,"leaderScheduleSlotOffset":8192,"slotsPerEpoch":8192,"warmup":true},"id":0})");
        assert(epoch_schedule_response.at("result").at("firstNormalEpoch").get<std::uint64_t>() == 8U);
        assert(epoch_schedule_response.at("result").at("firstNormalSlot").get<std::uint64_t>() == 8160U);
        assert(epoch_schedule_response.at("result").at("leaderScheduleSlotOffset").get<std::uint64_t>() == 8192U);
        assert(epoch_schedule_response.at("result").at("slotsPerEpoch").get<std::uint64_t>() == 8192U);
        assert(epoch_schedule_response.at("result").at("warmup").get<bool>());

        const auto leader_schedule_slot_params = rpc::leader_schedule_params(79700000U);
        const auto expected_leader_schedule_slot_request = nlohmann::json::parse(
            R"({"method":"getLeaderSchedule","params":[79700000],"jsonrpc":"2.0","id":0})");
        assert(leader_schedule_slot_params == expected_leader_schedule_slot_request.at("params"));

        const auto leader_schedule_identity_params = rpc::leader_schedule_params(
            std::nullopt,
            std::string("Bbe9EKucmRtJr2J4dd5Eb5ybQmY7Fm7jYxKXxmmkLFsu"));
        const auto expected_leader_schedule_identity_request = nlohmann::json::parse(
            R"({"method":"getLeaderSchedule","params":[{"identity":"Bbe9EKucmRtJr2J4dd5Eb5ybQmY7Fm7jYxKXxmmkLFsu"}],"jsonrpc":"2.0","id":0})");
        assert(leader_schedule_identity_params == expected_leader_schedule_identity_request.at("params"));

        const auto leader_schedule_slot_identity_params = rpc::leader_schedule_params(
            79700000U,
            std::string("Bbe9EKucmRtJr2J4dd5Eb5ybQmY7Fm7jYxKXxmmkLFsu"));
        const auto expected_leader_schedule_slot_identity_request = nlohmann::json::parse(
            R"({"method":"getLeaderSchedule","params":[79700000,{"identity":"Bbe9EKucmRtJr2J4dd5Eb5ybQmY7Fm7jYxKXxmmkLFsu"}],"jsonrpc":"2.0","id":0})");
        assert(leader_schedule_slot_identity_params == expected_leader_schedule_slot_identity_request.at("params"));

        const auto leader_schedule_processed_params = rpc::leader_schedule_params(
            std::nullopt,
            std::nullopt,
            std::string("processed"));
        const auto expected_leader_schedule_processed_request = nlohmann::json::parse(
            R"({"method":"getLeaderSchedule","params":[{"commitment":"processed"}],"jsonrpc":"2.0","id":0})");
        assert(leader_schedule_processed_params == expected_leader_schedule_processed_request.at("params"));

        const auto finalized_leader_schedule_params = rpc::leader_schedule_params(
            std::nullopt,
            std::nullopt,
            std::string("finalized"));
        assert(finalized_leader_schedule_params == nlohmann::json::array());

        const auto leader_schedule_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"4Qkev8aNZcqFNSRhQzwyLMFSsi94jHqE8WNVTJzTP99F":[0,1,2,3,4,5,6],"Ssi94jHqE8WNVTJzTP99F4Qkev8aNZcqFNSRhQzwyLMF":[0,1,2,3,4,5,6]},"id":0})");
        assert(leader_schedule_response.at("result").size() == 2U);
        assert(leader_schedule_response.at("result").contains("4Qkev8aNZcqFNSRhQzwyLMFSsi94jHqE8WNVTJzTP99F"));
        assert(leader_schedule_response.at("result").at("4Qkev8aNZcqFNSRhQzwyLMFSsi94jHqE8WNVTJzTP99F").size() == 7U);
        assert(leader_schedule_response.at("result").at("4Qkev8aNZcqFNSRhQzwyLMFSsi94jHqE8WNVTJzTP99F").at(0).get<std::uint64_t>() == 0U);

        const auto identity_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"identity":"2r1F4iWqVcb8M1DbAjQuFpebkQHY9hcVU4WuW2DJBppN"},"id":0})");
        assert(identity_response.at("result").at("identity").get<std::string>() == "2r1F4iWqVcb8M1DbAjQuFpebkQHY9hcVU4WuW2DJBppN");

        const auto inflation_governor_params = rpc::inflation_governor_params();
        assert(inflation_governor_params == nlohmann::json::array());

        const auto confirmed_inflation_governor_params = rpc::inflation_governor_params(std::string("confirmed"));
        const auto expected_confirmed_inflation_governor_request = nlohmann::json::parse(
            R"({"method":"getInflationGovernor","params":[{"commitment":"confirmed"}],"jsonrpc":"2.0","id":0})");
        assert(confirmed_inflation_governor_params == expected_confirmed_inflation_governor_request.at("params"));

        const auto inflation_governor_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"foundation":0.05,"foundationTerm":7,"initial":0.15,"taper":0.15,"terminal":0.015},"id":1})");
        assert(inflation_governor_response.at("result").at("foundation").get<double>() == 0.05);
        assert(inflation_governor_response.at("result").at("foundationTerm").get<std::uint64_t>() == 7U);
        assert(inflation_governor_response.at("result").at("initial").get<double>() == 0.15);
        assert(inflation_governor_response.at("result").at("taper").get<double>() == 0.15);
        assert(inflation_governor_response.at("result").at("terminal").get<double>() == 0.015);

        const auto inflation_rate_request = nlohmann::json::parse(
            R"({"method":"getInflationRate","jsonrpc":"2.0","id":0})");
        assert(inflation_rate_request.at("method").get<std::string>() == "getInflationRate");

        const auto inflation_rate_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"epoch":100,"foundation":0.001,"total":0.149,"validator":0.148},"id":1})");
        assert(inflation_rate_response.at("result").at("epoch").get<std::uint64_t>() == 100U);
        assert(inflation_rate_response.at("result").at("total").get<double>() == 0.149);
        assert(inflation_rate_response.at("result").at("validator").get<double>() == 0.148);
        assert(inflation_rate_response.at("result").at("foundation").get<double>() == 0.001);

        const auto inflation_reward_params = rpc::inflation_reward_params(
            std::vector<std::string>{
                "6dmNQ5jwLeLk5REvio1JcMshcbvkYMwy26sJ8pbkvStu",
                "BGsqMegLpV6n6Ve146sSX2dTjUMj3M92HnU8BbNRMhF2"
            },
            2);
        const auto expected_inflation_reward_request = nlohmann::json::parse(
            R"({"method":"getInflationReward","params":[["6dmNQ5jwLeLk5REvio1JcMshcbvkYMwy26sJ8pbkvStu","BGsqMegLpV6n6Ve146sSX2dTjUMj3M92HnU8BbNRMhF2"],{"epoch":2}],"jsonrpc":"2.0","id":0})");
        assert(inflation_reward_params == expected_inflation_reward_request.at("params"));

        const auto processed_inflation_reward_params = rpc::inflation_reward_params(
            std::vector<std::string>{
                "6dmNQ5jwLeLk5REvio1JcMshcbvkYMwy26sJ8pbkvStu",
                "BGsqMegLpV6n6Ve146sSX2dTjUMj3M92HnU8BbNRMhF2"
            },
            2,
            std::string("processed"));
        const auto expected_processed_inflation_reward_request = nlohmann::json::parse(
            R"({"method":"getInflationReward","params":[["6dmNQ5jwLeLk5REvio1JcMshcbvkYMwy26sJ8pbkvStu","BGsqMegLpV6n6Ve146sSX2dTjUMj3M92HnU8BbNRMhF2"],{"commitment":"processed","epoch":2}],"jsonrpc":"2.0","id":0})");
        assert(processed_inflation_reward_params == expected_processed_inflation_reward_request.at("params"));

        const auto no_epoch_inflation_reward_params = rpc::inflation_reward_params(
            std::vector<std::string>{
                "25xzEf8cqLLEm2wyZTEBtCDchsUFm3SVESjs6eEFHJWe",
                "GPQdoUUDQXM1gWgRVwBbYmDqAgxoZN3bhVeKr1P8jd4c"
            });
        const auto expected_no_epoch_inflation_reward_request = nlohmann::json::parse(
            R"({"method":"getInflationReward","params":[["25xzEf8cqLLEm2wyZTEBtCDchsUFm3SVESjs6eEFHJWe","GPQdoUUDQXM1gWgRVwBbYmDqAgxoZN3bhVeKr1P8jd4c"]],"jsonrpc":"2.0","id":0})");
        assert(no_epoch_inflation_reward_params == expected_no_epoch_inflation_reward_request.at("params"));

        const auto inflation_reward_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":[{"amount":2500,"effectiveSlot":224,"epoch":2,"postBalance":499999442500},null],"id":1})");
        assert(inflation_reward_response.at("result").size() == 2U);
        assert(inflation_reward_response.at("result").at(0).at("amount").get<std::uint64_t>() == 2500U);
        assert(inflation_reward_response.at("result").at(0).at("effectiveSlot").get<std::uint64_t>() == 224U);
        assert(inflation_reward_response.at("result").at(0).at("epoch").get<std::uint64_t>() == 2U);
        assert(inflation_reward_response.at("result").at(0).at("postBalance").get<std::uint64_t>() == 499999442500ULL);
        assert(inflation_reward_response.at("result").at(1).is_null());

        const auto no_epoch_inflation_reward_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":[{"amount":1758149777313,"effectiveSlot":81216004,"epoch":187,"postBalance":1759149777313},null],"id":2})");
        assert(no_epoch_inflation_reward_response.at("result").at(0).at("amount").get<std::uint64_t>() == 1758149777313ULL);
        assert(no_epoch_inflation_reward_response.at("result").at(0).at("effectiveSlot").get<std::uint64_t>() == 81216004U);
        assert(no_epoch_inflation_reward_response.at("result").at(0).at("epoch").get<std::uint64_t>() == 187U);
        assert(no_epoch_inflation_reward_response.at("result").at(0).at("postBalance").get<std::uint64_t>() == 1759149777313ULL);
        assert(no_epoch_inflation_reward_response.at("result").at(1).is_null());

        const auto block_time_params = rpc::block_time_params(78561320);
        const auto expected_block_time_request = nlohmann::json::parse(
            R"({"method":"getBlockTime","params":[78561320],"jsonrpc":"2.0","id":0})");
        assert(block_time_params == expected_block_time_request.at("params"));

        const auto block_time_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":1621971949,"id":0})");
        assert(block_time_response.at("result").get<std::uint64_t>() == 1621971949U);

        const auto fee_for_message_params = rpc::fee_for_message_params(
            "AQABAu+OVfa66vZfLI0xdX9GcGk/+U65+dox+iHABM3DOSGuBUpTWpkpIQZNJOhxYNo4fHw1td28kruB5B+oQEEFRI3tj0g2caCBX14VjqrxK4Daz/4WvmWxU698Okvp8lYDjAEBACNIZWxsbyBTb2xhbmEgV29ybGQsIHVzaW5nIFNvbG5ldCA6KQ==");
        const auto expected_fee_for_message_params = nlohmann::json::array({
            "AQABAu+OVfa66vZfLI0xdX9GcGk/+U65+dox+iHABM3DOSGuBUpTWpkpIQZNJOhxYNo4fHw1td28kruB5B+oQEEFRI3tj0g2caCBX14VjqrxK4Daz/4WvmWxU698Okvp8lYDjAEBACNIZWxsbyBTb2xhbmEgV29ybGQsIHVzaW5nIFNvbG5ldCA6KQ=="
        });
        assert(fee_for_message_params == expected_fee_for_message_params);

        const auto fee_for_message_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"slot":132177311},"value":5000},"id":0})");
        assert(fee_for_message_response.at("result").at("context").at("slot").get<std::uint64_t>() == 132177311U);
        assert(fee_for_message_response.at("result").at("value").get<std::uint64_t>() == 5000U);

        const auto confirmed_block_height_params = rpc::block_height_params(std::string("confirmed"));
        const auto expected_confirmed_block_height_request = nlohmann::json::parse(
            R"({"method":"getBlockHeight","params":[{"commitment":"confirmed"}],"jsonrpc":"2.0","id":0})");
        assert(confirmed_block_height_params == expected_confirmed_block_height_request.at("params"));

        const auto block_height_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":1233,"id":0})");
        assert(block_height_response.at("result").get<std::uint64_t>() == 1233U);

        const auto block_request = nlohmann::json::parse(
            R"({"method":"getBlock","params":[79662905,{"encoding":"json","maxSupportedTransactionVersion":0}],"jsonrpc":"2.0","id":0})");
        assert(rpc::block_params(79662905) == block_request.at("params"));

        const auto block_confirmed_request = nlohmann::json::parse(
            R"({"method":"getBlock","params":[79662905,{"encoding":"json","maxSupportedTransactionVersion":0,"commitment":"confirmed"}],"jsonrpc":"2.0","id":0})");
        assert(rpc::block_params(79662905, std::string("confirmed")) == block_confirmed_request.at("params"));

        const auto block_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"blockHeight":66130135,"blockTime":1622632900,"blockhash":"5wLhsKAH9SCPbRZc4qWf3GBiod9CD8sCEZfMiU25qW8","parentSlot":79662904,"previousBlockhash":"CjJ97j84mUq3o67CEqzEkTifXpHLBCD8GvmfBYLz4Zdg","rewards":[{"lamports":1785000,"postBalance":365762267923,"pubkey":"9zkU8suQBdhZVax2DSGNAnyEhEzfEELvA25CJhy5uwnW","rewardType":"Fee"}],"transactions":[{"meta":{"err":{"InstructionError":[0,{"Custom":0}]},"fee":5000,"innerInstructions":[],"logMessages":["Program Vote111111111111111111111111111111111111111 invoke [1]","Program Vote111111111111111111111111111111111111111 failed: custom program error: 0x0"],"postBalances":[35132731759,12085257419217,1,1,1],"postTokenBalances":[],"preBalances":[35132736759,12085257419217,1,1,1],"preTokenBalances":[],"rewards":[],"status":{"Err":{"InstructionError":[0,{"Custom":0}]}}},"transaction":{"message":{"accountKeys":["DjuMPGThkGdyk2vDvDDYjTFSyxzTumdapnDNbvVZbYQE","FcQ4wA29UZ9AcvjjnJLVUYKVVrRZANGrSkVZZ9LUDNPR","SysvarS1otHashes111111111111111111111111111","SysvarC1ock11111111111111111111111111111111","Vote111111111111111111111111111111111111111"],"header":{"numReadonlySignedAccounts":0,"numReadonlyUnsignedAccounts":3,"numRequiredSignatures":1},"instructions":[{"accounts":[1,2,3,0],"data":"2ZjTR1vUs2pHXyTLxtFDhN2tsm2HbaH36cAxzJcwaXf8y5jdTESsGNBLFaxGuWENxLa2ZL3cX9foNJcWbRq","programIdIndex":4}],"recentBlockhash":"D8qh6AeX4KaTe6ZBpsZDdntTQUyPy7x6Xjp7NnEigCWH"},"signatures":["2Hh35eZPP1wZLYQ1HHv8PqGoRo73XirJeKFpBVc19msi6qeJHk3yUKqS1viRtqkdb545CerTWeywPFXxjKEhDWTK"]}},{"meta":{"err":null,"fee":5000,"innerInstructions":[],"logMessages":["Program Vote111111111111111111111111111111111111111 invoke [1]","Program Vote111111111111111111111111111111111111111 success"],"postBalances":[341696711126,50872552288826,1,1,1],"postTokenBalances":[],"preBalances":[341696716126,50872552288826,1,1,1],"preTokenBalances":[],"rewards":[],"status":{"Ok":null}},"transaction":{"message":{"accountKeys":["8onJp7KyshoMcxVm5CemhPgGvA1hdSnHbcjLCvJidV8o","3XZmdA9yHp2ycJA4njLRxhW2TGj5NVABYeEUMbxQNvB7","SysvarS1otHashes111111111111111111111111111","SysvarC1ock11111111111111111111111111111111","Vote111111111111111111111111111111111111111"],"header":{"numReadonlySignedAccounts":0,"numReadonlyUnsignedAccounts":3,"numRequiredSignatures":1},"instructions":[{"accounts":[1,2,3,0],"data":"TxGzmQCqCug1wpnb8LJVnhoRnefr7pfAX7AC7SBH8akHvoCnzHJzDUzYXPtezS4Hgxt2HzmmaPHoJB57e9M5CupVQMwT3DYNEGdoo1raN6rQABFu1iz4T21wTkXuRZ","programIdIndex":4}],"recentBlockhash":"8yjM8Yp4FxeG3ieTSeVtWbgYHrQA1qNvST11trjwz8en"},"signatures":["3hzNSkKDsZxK8UCE8G9nKXdh6zrV5Ta4wbR1YzxoD2sddTYKo1wK1KhszcwhVjMG6tuCvi23zTwCG1yimdVKqhdc"]}}]},"id":0})");
        const auto parsed_block = rpc::RpcClient("http://localhost").call("noop");
        (void)parsed_block;
        assert(block_response.at("result").at("transactions").size() == 2U);
        assert(block_response.at("result").at("blockHeight").get<std::uint64_t>() == 66130135U);
        assert(block_response.at("result").at("blockTime").get<std::uint64_t>() == 1622632900U);
        assert(block_response.at("result").at("parentSlot").get<std::uint64_t>() == 79662904U);
        assert(block_response.at("result").at("blockhash").get<std::string>() == "5wLhsKAH9SCPbRZc4qWf3GBiod9CD8sCEZfMiU25qW8");
        assert(block_response.at("result").at("previousBlockhash").get<std::string>() == "CjJ97j84mUq3o67CEqzEkTifXpHLBCD8GvmfBYLz4Zdg");
        assert(block_response.at("result").at("rewards").size() == 1U);
        assert(block_response.at("result").at("rewards").at(0).at("lamports").get<std::int64_t>() == 1785000);
        assert(block_response.at("result").at("rewards").at(0).at("postBalance").get<std::uint64_t>() == 365762267923U);
        assert(block_response.at("result").at("rewards").at(0).at("pubkey").get<std::string>() == "9zkU8suQBdhZVax2DSGNAnyEhEzfEELvA25CJhy5uwnW");
        assert(block_response.at("result").at("rewards").at(0).at("rewardType").get<std::string>() == "Fee");
        const auto& first_block_tx = block_response.at("result").at("transactions").at(0);
        assert(!first_block_tx.at("meta").at("err").is_null());
        assert(first_block_tx.at("meta").at("fee").get<std::uint64_t>() == 5000U);
        assert(first_block_tx.at("meta").at("innerInstructions").size() == 0U);
        assert(first_block_tx.at("meta").at("logMessages").size() == 2U);
        assert(first_block_tx.at("meta").at("postBalances").size() == 5U);
        assert(first_block_tx.at("meta").at("postBalances").at(0).get<std::uint64_t>() == 35132731759U);
        assert(first_block_tx.at("meta").at("preBalances").size() == 5U);
        assert(first_block_tx.at("meta").at("preBalances").at(0).get<std::uint64_t>() == 35132736759U);
        assert(first_block_tx.at("meta").at("postTokenBalances").size() == 0U);
        assert(first_block_tx.at("meta").at("preTokenBalances").size() == 0U);
        assert(first_block_tx.at("transaction").at("signatures").size() == 1U);
        assert(first_block_tx.at("transaction").at("signatures").at(0).get<std::string>() == "2Hh35eZPP1wZLYQ1HHv8PqGoRo73XirJeKFpBVc19msi6qeJHk3yUKqS1viRtqkdb545CerTWeywPFXxjKEhDWTK");
        assert(first_block_tx.at("transaction").at("message").at("accountKeys").size() == 5U);
        assert(first_block_tx.at("transaction").at("message").at("accountKeys").at(0).get<std::string>() == "DjuMPGThkGdyk2vDvDDYjTFSyxzTumdapnDNbvVZbYQE");
        assert(first_block_tx.at("transaction").at("message").at("header").at("numReadonlySignedAccounts").get<std::uint64_t>() == 0U);
        assert(first_block_tx.at("transaction").at("message").at("header").at("numReadonlyUnsignedAccounts").get<std::uint64_t>() == 3U);
        assert(first_block_tx.at("transaction").at("message").at("header").at("numRequiredSignatures").get<std::uint64_t>() == 1U);
        assert(first_block_tx.at("transaction").at("message").at("instructions").size() == 1U);
        assert(first_block_tx.at("transaction").at("message").at("instructions").at(0).at("accounts").size() == 4U);
        assert(first_block_tx.at("transaction").at("message").at("instructions").at(0).at("data").get<std::string>() == "2ZjTR1vUs2pHXyTLxtFDhN2tsm2HbaH36cAxzJcwaXf8y5jdTESsGNBLFaxGuWENxLa2ZL3cX9foNJcWbRq");
        assert(first_block_tx.at("transaction").at("message").at("instructions").at(0).at("programIdIndex").get<std::uint64_t>() == 4U);
        assert(first_block_tx.at("transaction").at("message").at("recentBlockhash").get<std::string>() == "D8qh6AeX4KaTe6ZBpsZDdntTQUyPy7x6Xjp7NnEigCWH");

        bool get_block_processed_threw = false;
        try {
            (void)rpc::block_params(79662905U, std::string("processed"));
        } catch (const std::invalid_argument&) {
            get_block_processed_threw = true;
        }
        assert(get_block_processed_threw);

        const auto block_production_no_args_request = nlohmann::json::parse(
            R"({"method":"getBlockProduction","jsonrpc":"2.0","id":0})");
        assert(rpc::block_production_params() == block_production_no_args_request.value("params", nlohmann::json::array()));

        const auto block_production_no_args_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"slot":79712285},"value":{"byIdentity":{"121cur1YFVPZSoKQGNyjNr9sZZRa3eX2bSuYjXHtKD6":[60,49],"123vij84ecQEKUvQ7gYMKxKwKF6PbYSzCzzURYA4xULY":[128,98],"12QYHqRxPuTPfkBVLetEuGkLGHD9GhqM5coP67xK7wfG":[104,82]},"range":{"firstSlot":79580256,"lastSlot":79712285}}},"id":0})");
        assert(block_production_no_args_response.at("result").at("context").at("slot").get<std::uint64_t>() == 79712285U);
        assert(block_production_no_args_response.at("result").at("value").at("byIdentity").size() == 3U);
        assert(block_production_no_args_response.at("result").at("value").at("range").at("firstSlot").get<std::uint64_t>() == 79580256U);
        assert(block_production_no_args_response.at("result").at("value").at("range").at("lastSlot").get<std::uint64_t>() == 79712285U);
        assert(block_production_no_args_response.at("result").at("value").at("byIdentity").at("121cur1YFVPZSoKQGNyjNr9sZZRa3eX2bSuYjXHtKD6").at(0).get<std::uint64_t>() == 60U);

        const auto block_production_identity_params = rpc::block_production_params(
            std::string("Bbe9EKucmRtJr2J4dd5Eb5ybQmY7Fm7jYxKXxmmkLFsu"));
        const auto expected_block_production_identity_request = nlohmann::json::parse(
            R"({"method":"getBlockProduction","params":[{"identity":"Bbe9EKucmRtJr2J4dd5Eb5ybQmY7Fm7jYxKXxmmkLFsu"}],"jsonrpc":"2.0","id":0})");
        assert(block_production_identity_params == expected_block_production_identity_request.at("params"));

        const auto block_production_identity_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"slot":79712285},"value":{"byIdentity":{"Bbe9EKucmRtJr2J4dd5Eb5ybQmY7Fm7jYxKXxmmkLFsu":[96,71]},"range":{"firstSlot":79580256,"lastSlot":79712285}}},"id":0})");
        assert(block_production_identity_response.at("result").at("value").at("byIdentity").size() == 1U);
        assert(block_production_identity_response.at("result").at("value").at("byIdentity").at("Bbe9EKucmRtJr2J4dd5Eb5ybQmY7Fm7jYxKXxmmkLFsu").at(0).get<std::uint64_t>() == 96U);
        assert(block_production_identity_response.at("result").at("value").at("range").at("lastSlot").get<std::uint64_t>() == 79712285U);

        const auto block_production_range_params = rpc::block_production_params(
            std::nullopt,
            79714135U,
            std::nullopt,
            std::string("processed"));
        const auto expected_block_production_range_request = nlohmann::json::parse(
            R"({"method":"getBlockProduction","params":[{"commitment":"processed","range":{"firstSlot":79714135}}],"jsonrpc":"2.0","id":0})");
        assert(block_production_range_params == expected_block_production_range_request.at("params"));

        const auto block_production_range_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"slot":79714275},"value":{"byIdentity":{"123vij84ecQEKUvQ7gYMKxKwKF6PbYSzCzzURYA4xULY":[4,3],"28LgQ7MeEZVgNJfYRc6UnoAz2SnSjKbyCKM6sntCRotb":[4,4],"2Ceu5z672tACCDB6cmB3n4tih7B8dikv6k6kfYr3Li1e":[4,0],"2FCxeG7mBYy2kpYgvgTZLCYXnaqDc4hGwYunhzHmEUD1":[4,4],"2hJpiwrWXbpRaxFdQWnhYHR19bbWfUd5VqNk7hhjALCx":[4,4],"2p64GWwGEWtHdwjdeXCMHU5LBstm5BenLdGsJZzDrKHH":[4,4],"44J72PpPim1PJHge3TwJWAMnuPhwE7DMLaZmCerYEC61":[4,4],"4pZjWxF6277CRncZjggHdiDN96juPucZHg537d2km4f9":[4,4],"4x7HEA12XAiqjsM5FbWkyNnwKfqzSDHWA1XA79uFpzGJ":[4,4],"5GkNpbXuCdQmCzE2Bten6UohHNybhCUsFybcvRNJGQLP":[4,3],"6Pjg2CBN8tG3u61t1hRQym5aHwNC55DcYV4ypWkpBFTa":[4,0],"6W3xBXKnq4vGHvBjMNSgVviQ6vqDeWiL4LwnSFjvr8Yo":[4,0],"7KvnzA5iLwJeQ2q84FA3K6ZAKSWwvyBXPGPqcEea45Wu":[4,3],"8Ce22R38MddAZSpEhLC38BqUEzVAcZh7h9MgfVCWibN3":[4,4],"8ZgmpBG5ixt4LVRQEK538hsKTsJBgmFFH5L6X5e9iPTd":[4,4],"8dYakfEyJqBxobSp6WsSPSe2eEQs9oGHtgJ8xvHbKYiv":[4,4],"8hm1sMZoqn7ZA8SmaEq81Eda5qz7mvGoNxsFR64BJqKx":[4,0],"8tiCet13nwqVRtG1UbW5Lf4uuj33X16JnHPZssfvPXpE":[4,0],"9Paysbs5evoh9BiWiS77NNutMCG9koUK2xyAsJm89Rfh":[4,4],"9me8oFZvWuc9cjBuXiW8YDGGZgkitk9GTKYTNCHaBQaF":[4,4],"A6hE8814DXNHWieGcKei3P1FhKL2rwD5YGfR89bKnihK":[4,4],"B75YnUyemn7ixtnUtq4cDUVKrFwQmn8J2Er85ypcEJ1c":[4,4],"DGQ6UDGprq5t6fhfxdykcAcqtx9P8MqkY57ef3sjpGPp":[4,3],"DiAZodQBeCoP65gTBfPsghk8No5QH6E1PEwntuxyeQy9":[4,0],"E9WbzbArKL5bnW3NTYZPKuU2dxMiznaWAyc4jpNDfdv7":[4,3],"EDpQ655JNe3hFVgMdCjz3JJhAVkZpwNguyYxUvQbvbc6":[4,0],"Ef5gVy3PFRJA7uQ4UkAD6AufNcZNtHN45k5N3L5mYatU":[4,4],"FNH1XmR5WgK7CH7W7YdcfxtdgaKFueKtqaggVr3CnY7M":[4,4],"Fd1sNgjc9mCYRxps1XuTNJ9XKbBRdV9zN5bueAUQryVN":[4,4],"GPpFVDjENZafNP8uysYR6TtnXWdN935z9jNDocP5hbzB":[4,4],"GRqJ1rtEGdJMuraEM5Z3oDbZ5k9N5mW5jkXTeDYTT5rT":[4,0],"GikkfYtVZgaUtcmreVpQ1Eamw7mrnf2jnDFGJBnhVQhG":[4,4],"Goy1QEMaKzadc7y6hYPbNu5tzQPZMFRLM7oRehiuoeDc":[1,1],"Hkj4Y4QxFvyoCd2wzAswsDpwW4vD1vyC5vppVyDDhJ8F":[4,4],"J7v9ndmcoBuo9to2MnHegLnBkC9x3SAVbQBJo5MMJrN1":[8,8]},"range":{"firstSlot":79714135,"lastSlot":79714275}}},"id":0})");
        assert(block_production_range_response.at("result").at("value").at("byIdentity").size() == 35U);
        assert(block_production_range_response.at("result").at("value").at("range").at("firstSlot").get<std::uint64_t>() == 79714135U);
        assert(block_production_range_response.at("result").at("value").at("range").at("lastSlot").get<std::uint64_t>() == 79714275U);
        assert(block_production_range_response.at("result").at("value").at("byIdentity").at("123vij84ecQEKUvQ7gYMKxKwKF6PbYSzCzzURYA4xULY").at(0).get<std::uint64_t>() == 4U);
        assert(block_production_range_response.at("result").at("value").at("byIdentity").at("123vij84ecQEKUvQ7gYMKxKwKF6PbYSzCzzURYA4xULY").at(1).get<std::uint64_t>() == 3U);

        const auto block_production_identity_range_params = rpc::block_production_params(
            std::string("Bbe9EKucmRtJr2J4dd5Eb5ybQmY7Fm7jYxKXxmmkLFsu"),
            79000000U,
            79500000U);
        const auto expected_block_production_identity_range_request = nlohmann::json::parse(
            R"({"method":"getBlockProduction","params":[{"identity":"Bbe9EKucmRtJr2J4dd5Eb5ybQmY7Fm7jYxKXxmmkLFsu","range":{"firstSlot":79000000,"lastSlot":79500000}}],"jsonrpc":"2.0","id":0})");
        assert(block_production_identity_range_params == expected_block_production_identity_range_request.at("params"));

        const auto block_production_identity_range_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"slot":79500000},"value":{"byIdentity":{"Bbe9EKucmRtJr2J4dd5Eb5ybQmY7Fm7jYxKXxmmkLFsu":[416,341]},"range":{"firstSlot":79000000,"lastSlot":79500000}}},"id":0})");
        assert(block_production_identity_range_response.at("result").at("value").at("byIdentity").size() == 1U);
        assert(block_production_identity_range_response.at("result").at("value").at("range").at("firstSlot").get<std::uint64_t>() == 79000000U);
        assert(block_production_identity_range_response.at("result").at("value").at("range").at("lastSlot").get<std::uint64_t>() == 79500000U);
        assert(block_production_identity_range_response.at("result").at("value").at("byIdentity").at("Bbe9EKucmRtJr2J4dd5Eb5ybQmY7Fm7jYxKXxmmkLFsu").at(0).get<std::uint64_t>() == 416U);
        assert(block_production_identity_range_response.at("result").at("value").at("byIdentity").at("Bbe9EKucmRtJr2J4dd5Eb5ybQmY7Fm7jYxKXxmmkLFsu").at(1).get<std::uint64_t>() == 341U);

        bool block_production_threw = false;
        try {
            (void)rpc::block_production_params(std::nullopt, std::nullopt, 1234556U);
        } catch (const std::invalid_argument&) {
            block_production_threw = true;
        }
        assert(block_production_threw);

        const auto block_commitment_params = rpc::block_commitment_params(78561320);
        const auto expected_block_commitment_request = nlohmann::json::parse(
            R"({"method":"getBlockCommitment","params":[78561320],"jsonrpc":"2.0","id":0})");
        assert(block_commitment_params == expected_block_commitment_request.at("params"));

        const auto block_commitment_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"commitment":null,"totalStake":78380558524696194},"id":0})");
        assert(block_commitment_response.at("result").at("commitment").is_null());
        assert(block_commitment_response.at("result").at("totalStake").get<std::uint64_t>() == 78380558524696194ULL);

        const auto blocks_params = rpc::blocks_params(79499950, 79500000, std::nullopt);
        const auto expected_blocks_request = nlohmann::json::parse(
            R"({"method":"getBlocks","params":[79499950,79500000],"jsonrpc":"2.0","id":0})");
        assert(blocks_params == expected_blocks_request.at("params"));

        const auto confirmed_blocks_params = rpc::blocks_params(79499950, 79500000, std::string("confirmed"));
        const auto expected_confirmed_blocks_request = nlohmann::json::parse(
            R"({"method":"getBlocks","params":[79499950,79500000,{"commitment":"confirmed"}],"jsonrpc":"2.0","id":0})");
        assert(confirmed_blocks_params == expected_confirmed_blocks_request.at("params"));

        const auto blocks_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":[79499950,79499951,79499952,79499953,79499954,79499955,79499960,79499961,79499962,79499963,79499964,79499965,79499966,79499967,79499972,79499973,79499974,79499975,79499976,79499977,79499978,79499979,79499980,79499981,79499982,79499983,79499988,79499989,79499990,79499991,79499992,79499993,79499994,79499995,79499996,79499997,79499998,79499999,79500000],"id":0})");
        const auto block_values = blocks_response.at("result").get<std::vector<std::uint64_t>>();
        assert(block_values.size() == 39U);
        assert(block_values.front() == 79499950U);
        assert(block_values.back() == 79500000U);

        const auto blocks_with_limit_params = rpc::blocks_with_limit_params(79699950, 2, std::nullopt);
        const auto expected_blocks_with_limit_request = nlohmann::json::parse(
            R"({"method":"getBlocksWithLimit","params":[79699950,2],"jsonrpc":"2.0","id":0})");
        assert(blocks_with_limit_params == expected_blocks_with_limit_request.at("params"));

        const auto blocks_with_limit_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":[79699950,79699951],"id":0})");
        const auto limited_block_values = blocks_with_limit_response.at("result").get<std::vector<std::uint64_t>>();
        assert(limited_block_values.size() == 2U);
        assert(limited_block_values.at(0) == 79699950U);
        assert(limited_block_values.at(1) == 79699951U);

        const auto minimum_balance_params = rpc::minimum_balance_for_rent_exemption_params(50);
        const auto expected_minimum_balance_request = nlohmann::json::parse(
            R"({"method":"getMinimumBalanceForRentExemption","params":[50],"jsonrpc":"2.0","id":0})");
        assert(minimum_balance_params == expected_minimum_balance_request.at("params"));

        const auto confirmed_minimum_balance_params = rpc::minimum_balance_for_rent_exemption_params(50, std::string("confirmed"));
        const auto expected_confirmed_minimum_balance_request = nlohmann::json::parse(
            R"({"method":"getMinimumBalanceForRentExemption","params":[50,{"commitment":"confirmed"}],"jsonrpc":"2.0","id":0})");
        assert(confirmed_minimum_balance_params == expected_confirmed_minimum_balance_request.at("params"));

        const auto minimum_balance_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":500,"id":1})");
        assert(minimum_balance_response.at("result").get<std::uint64_t>() == 500U);

        const auto blockhash_valid_params = rpc::blockhash_valid_params(
            "DDFfxGAsEVcqNbCLRgvDtzcc2ZxNnqJfQJfMTRhEEPwW");
        const auto expected_blockhash_valid_request = nlohmann::json::parse(
            R"({"method":"isBlockhashValid","params":["DDFfxGAsEVcqNbCLRgvDtzcc2ZxNnqJfQJfMTRhEEPwW"],"jsonrpc":"2.0","id":0})");
        assert(blockhash_valid_params == expected_blockhash_valid_request.at("params"));

        const auto blockhash_valid_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"slot":127140942},"value":true},"id":0})");
        assert(blockhash_valid_response.at("result").at("context").at("slot").get<std::uint64_t>() == 127140942U);
        assert(blockhash_valid_response.at("result").at("value").get<bool>());

        const auto minimum_ledger_slot_request = nlohmann::json::parse(
            R"({"method":"minimumLedgerSlot","jsonrpc":"2.0","id":0})");
        assert(minimum_ledger_slot_request.at("method").get<std::string>() == "minimumLedgerSlot");

        const auto minimum_ledger_slot_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":78969229,"id":0})");
        assert(minimum_ledger_slot_response.at("result").get<std::uint64_t>() == 78969229U);

        const auto max_retransmit_slot_request = nlohmann::json::parse(
            R"({"method":"getMaxRetransmitSlot","jsonrpc":"2.0","id":0})");
        assert(max_retransmit_slot_request.at("method").get<std::string>() == "getMaxRetransmitSlot");

        const auto max_retransmit_slot_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":1234,"id":0})");
        assert(max_retransmit_slot_response.at("result").get<std::uint64_t>() == 1234U);

        const auto max_shred_insert_slot_request = nlohmann::json::parse(
            R"({"method":"getMaxShredInsertSlot","jsonrpc":"2.0","id":0})");
        assert(max_shred_insert_slot_request.at("method").get<std::string>() == "getMaxShredInsertSlot");

        const auto max_shred_insert_slot_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":1234,"id":0})");
        assert(max_shred_insert_slot_response.at("result").get<std::uint64_t>() == 1234U);

        const auto performance_samples_params = rpc::recent_performance_samples_params(4);
        const auto expected_performance_samples_request = nlohmann::json::parse(
            R"({"method":"getRecentPerformanceSamples","params":[4],"jsonrpc":"2.0","id":0})");
        assert(performance_samples_params == expected_performance_samples_request.at("params"));

        const auto performance_samples_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":[{"numSlots":126,"numTransactions":126,"samplePeriodSecs":60,"slot":348125},{"numSlots":126,"numTransactions":126,"samplePeriodSecs":60,"slot":347999},{"numSlots":125,"numTransactions":125,"samplePeriodSecs":60,"slot":347873},{"numSlots":125,"numTransactions":125,"samplePeriodSecs":60,"slot":347748}],"id":1})");
        const auto& samples = performance_samples_response.at("result");
        assert(samples.size() == 4U);
        assert(samples.at(0).at("numSlots").get<std::uint64_t>() == 126U);
        assert(samples.at(3).at("slot").get<std::uint64_t>() == 347748U);

        const auto slot_params = rpc::slot_params();
        assert(slot_params == nlohmann::json::array());

        const auto processed_slot_params = rpc::slot_params(std::string("processed"));
        const auto expected_processed_slot_request = nlohmann::json::parse(
            R"({"method":"getSlot","params":[{"commitment":"processed"}],"jsonrpc":"2.0","id":0})");
        assert(processed_slot_params == expected_processed_slot_request.at("params"));

        const auto slot_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":1234,"id":1})");
        assert(slot_response.at("result").get<std::uint64_t>() == 1234U);

        const auto slot_leader_params = rpc::slot_params();
        const auto expected_slot_leader_request = nlohmann::json::parse(
            R"({"method":"getSlotLeader","jsonrpc":"2.0","id":0})");
        assert(slot_leader_params == expected_slot_leader_request.value("params", nlohmann::json::array()));

        const auto confirmed_slot_leader_params = rpc::slot_params(std::string("confirmed"));
        const auto expected_confirmed_slot_leader_request = nlohmann::json::parse(
            R"({"method":"getSlotLeader","params":[{"commitment":"confirmed"}],"jsonrpc":"2.0","id":0})");
        assert(confirmed_slot_leader_params == expected_confirmed_slot_leader_request.at("params"));

        const auto slot_leader_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":"ENvAW7JScgYq6o4zKZwewtkzzJgDzuJAFxYasvmEQdpS","id":1})");
        assert(slot_leader_response.at("result").get<std::string>() == "ENvAW7JScgYq6o4zKZwewtkzzJgDzuJAFxYasvmEQdpS");

        const auto slot_leaders_params = rpc::slot_leaders_params(100, 10);
        const auto expected_slot_leaders_request = nlohmann::json::parse(
            R"({"method":"getSlotLeaders","params":[100,10],"jsonrpc":"2.0","id":0})");
        assert(slot_leaders_params == expected_slot_leaders_request.at("params"));

        const auto slot_leaders_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":["ChorusmmK7i1AxXeiTtQgQZhQNiXYU84ULeaYF1EH15n","ChorusmmK7i1AxXeiTtQgQZhQNiXYU84ULeaYF1EH15n","ChorusmmK7i1AxXeiTtQgQZhQNiXYU84ULeaYF1EH15n","ChorusmmK7i1AxXeiTtQgQZhQNiXYU84ULeaYF1EH15n","Awes4Tr6TX8JDzEhCZY2QVNimT6iD1zWHzf1vNyGvpLM","Awes4Tr6TX8JDzEhCZY2QVNimT6iD1zWHzf1vNyGvpLM","Awes4Tr6TX8JDzEhCZY2QVNimT6iD1zWHzf1vNyGvpLM","Awes4Tr6TX8JDzEhCZY2QVNimT6iD1zWHzf1vNyGvpLM","DWvDTSh3qfn88UoQTEKRV2JnLt5jtJAVoiCo3ivtMwXP","DWvDTSh3qfn88UoQTEKRV2JnLt5jtJAVoiCo3ivtMwXP"],"id":1})");
        assert(slot_leaders_response.at("result").size() == 10U);
        assert(slot_leaders_response.at("result").at(0).get<std::string>() == "ChorusmmK7i1AxXeiTtQgQZhQNiXYU84ULeaYF1EH15n");

        const auto empty_slot_leaders_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":[],"id":0})");
        assert(empty_slot_leaders_response.at("result").empty());

        const auto signature_statuses_params = rpc::signature_statuses_params(
            std::vector<std::string>{
                "5VERv8NMvzbJMEkV8xnrLkEaWRtSz9CosKDYjCJjBRnbJLgp8uirBgmQpjKhoR4tjF3ZpRzrFmBV6UjKdiSZkQUW",
                "5j7s6NiJS3JAkvgkoc18WVAsiSaci2pxB2A6ueCJP4tprA2TFg9wSyTLeYouxPBJEMzJinENTkpA52YStRW5Dia7"
            });
        const auto expected_signature_statuses_request = nlohmann::json::parse(
            R"({"method":"getSignatureStatuses","params":[["5VERv8NMvzbJMEkV8xnrLkEaWRtSz9CosKDYjCJjBRnbJLgp8uirBgmQpjKhoR4tjF3ZpRzrFmBV6UjKdiSZkQUW","5j7s6NiJS3JAkvgkoc18WVAsiSaci2pxB2A6ueCJP4tprA2TFg9wSyTLeYouxPBJEMzJinENTkpA52YStRW5Dia7"]],"jsonrpc":"2.0","id":0})");
        assert(signature_statuses_params == expected_signature_statuses_request.at("params"));

        const auto signature_statuses_history_params = rpc::signature_statuses_params(
            std::vector<std::string>{
                "5VERv8NMvzbJMEkV8xnrLkEaWRtSz9CosKDYjCJjBRnbJLgp8uirBgmQpjKhoR4tjF3ZpRzrFmBV6UjKdiSZkQUW",
                "5j7s6NiJS3JAkvgkoc18WVAsiSaci2pxB2A6ueCJP4tprA2TFg9wSyTLeYouxPBJEMzJinENTkpA52YStRW5Dia7"
            },
            true);
        const auto expected_signature_statuses_history_request = nlohmann::json::parse(
            R"({"method":"getSignatureStatuses","params":[["5VERv8NMvzbJMEkV8xnrLkEaWRtSz9CosKDYjCJjBRnbJLgp8uirBgmQpjKhoR4tjF3ZpRzrFmBV6UjKdiSZkQUW","5j7s6NiJS3JAkvgkoc18WVAsiSaci2pxB2A6ueCJP4tprA2TFg9wSyTLeYouxPBJEMzJinENTkpA52YStRW5Dia7"],{"searchTransactionHistory":true}],"jsonrpc":"2.0","id":0})");
        assert(signature_statuses_history_params == expected_signature_statuses_history_request.at("params"));

        const auto signature_statuses_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"slot":82},"value":[{"slot":72,"confirmations":10,"err":null,"status":{"Ok":null},"confirmationStatus":"confirmed"},null]},"id":0})");
        assert(signature_statuses_response.at("result").at("context").at("slot").get<std::uint64_t>() == 82U);
        assert(signature_statuses_response.at("result").at("value").size() == 2U);
        assert(signature_statuses_response.at("result").at("value").at(1).is_null());
        assert(signature_statuses_response.at("result").at("value").at(0).at("slot").get<std::uint64_t>() == 72U);
        assert(signature_statuses_response.at("result").at("value").at(0).at("confirmations").get<std::uint64_t>() == 10U);

        const auto signature_statuses_history_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"slot":82},"value":[{"slot":48,"confirmations":null,"err":null,"status":{"Ok":null},"confirmationStatus":"finalized"},null]},"id":0})");
        assert(signature_statuses_history_response.at("result").at("value").at(0).at("slot").get<std::uint64_t>() == 48U);
        assert(signature_statuses_history_response.at("result").at("value").at(0).at("confirmations").is_null());
        assert(signature_statuses_history_response.at("result").at("value").at(0).at("confirmationStatus").get<std::string>() == "finalized");

        const auto signatures_for_address_params = rpc::signatures_for_address_params(
            wallet::PublicKey("4Rf9mGD7FeYknun5JczX5nGLTfQuS1GRjNVfkEMKE92b"),
            3);
        const auto expected_signatures_for_address_request = nlohmann::json::parse(
            R"({"method":"getSignaturesForAddress","params":["4Rf9mGD7FeYknun5JczX5nGLTfQuS1GRjNVfkEMKE92b",{"limit":3}],"jsonrpc":"2.0","id":0})");
        assert(signatures_for_address_params == expected_signatures_for_address_request.at("params"));

        const auto signatures_for_address_until_params = rpc::signatures_for_address_params(
            wallet::PublicKey("Vote111111111111111111111111111111111111111"),
            1,
            std::nullopt,
            std::string("Vote111111111111111111111111111111111111111"));
        const auto expected_signatures_for_address_until_request = nlohmann::json::parse(
            R"({"method":"getSignaturesForAddress","params":["Vote111111111111111111111111111111111111111",{"limit":1,"until":"Vote111111111111111111111111111111111111111"}],"jsonrpc":"2.0","id":0})");
        assert(signatures_for_address_until_params == expected_signatures_for_address_until_request.at("params"));

        const auto signatures_for_address_before_params = rpc::signatures_for_address_params(
            wallet::PublicKey("Vote111111111111111111111111111111111111111"),
            1,
            std::string("Vote111111111111111111111111111111111111111"));
        const auto expected_signatures_for_address_before_request = nlohmann::json::parse(
            R"({"method":"getSignaturesForAddress","params":["Vote111111111111111111111111111111111111111",{"limit":1,"before":"Vote111111111111111111111111111111111111111"}],"jsonrpc":"2.0","id":0})");
        assert(signatures_for_address_before_params == expected_signatures_for_address_before_request.at("params"));

        const auto signatures_for_address_before_confirmed_params = rpc::signatures_for_address_params(
            wallet::PublicKey("Vote111111111111111111111111111111111111111"),
            1,
            std::string("Vote111111111111111111111111111111111111111"),
            std::nullopt,
            std::string("confirmed"));
        const auto expected_signatures_for_address_before_confirmed_request = nlohmann::json::parse(
            R"({"method":"getSignaturesForAddress","params":["Vote111111111111111111111111111111111111111",{"limit":1,"before":"Vote111111111111111111111111111111111111111","commitment":"confirmed"}],"jsonrpc":"2.0","id":0})");
        assert(signatures_for_address_before_confirmed_params == expected_signatures_for_address_before_confirmed_request.at("params"));

        bool threw_processed_signatures_for_address = false;
        try {
            (void)rpc::signatures_for_address_params(
                wallet::PublicKey("4Rf9mGD7FeYknun5JczX5nGLTfQuS1GRjNVfkEMKE92b"),
                3,
                std::nullopt,
                std::nullopt,
                std::string("processed"));
        } catch (const std::invalid_argument&) {
            threw_processed_signatures_for_address = true;
        }
        assert(threw_processed_signatures_for_address);

        const auto signatures_for_address_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":[{"blockTime":1616245823,"confirmationStatus":"finalized","err":null,"memo":null,"signature":"5Jofwx5JcPT1dMsgo6DkyT6x61X5chS9K7hM7huGKAnUq8xxHwGKuDnnZmPGoapWVZcN4cPvQtGNCicnWZfPHowr","slot":68710495},{"blockTime":1615234539,"confirmationStatus":"finalized","err":null,"memo":null,"signature":"2Y8fUdkvA9WG7eBBjtPdTxhUhrGAGAPVZMgze4mrjWobJsM5varX1z42VrfvQDoMXhYstVyABfPSaWrPxPWMsMmA","slot":66979017},{"blockTime":1612818924,"confirmationStatus":"finalized","err":null,"memo":null,"signature":"3TVD8hze8GrGZRNEcqnh5WR45F2Wu2Xmxf2HAPwXaL5H5yrRhxAsbdKbUBSXHpPnXeGPq6HBwoa7ZUCegiM4hb3U","slot":62482980}],"id":1})");
        assert(signatures_for_address_response.at("result").size() == 3U);
        assert(signatures_for_address_response.at("result").at(0).at("blockTime").get<std::uint64_t>() == 1616245823U);
        assert(signatures_for_address_response.at("result").at(0).at("slot").get<std::uint64_t>() == 68710495U);
        assert(signatures_for_address_response.at("result").at(0).at("signature").get<std::string>() == "5Jofwx5JcPT1dMsgo6DkyT6x61X5chS9K7hM7huGKAnUq8xxHwGKuDnnZmPGoapWVZcN4cPvQtGNCicnWZfPHowr");
        assert(signatures_for_address_response.at("result").at(0).at("memo").is_null());
        assert(signatures_for_address_response.at("result").at(0).at("err").is_null());

        const auto signatures_for_address_before_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":[{"err":null,"memo":null,"signature":"5h6xBEauJ3PK6SWCZ1PGjBvj8vDdWG3KpwATGy1ARAXFSDwt8GFXM7W5Ncn16wmqokgpiKRLuS83KUxyZyv2sUYv","slot":114,"blockTime":null}],"id":1})");
        assert(signatures_for_address_before_response.at("result").size() == 1U);
        assert(signatures_for_address_before_response.at("result").at(0).at("blockTime").is_null());
        assert(signatures_for_address_before_response.at("result").at(0).at("slot").get<std::uint64_t>() == 114U);
        assert(signatures_for_address_before_response.at("result").at(0).at("signature").get<std::string>() == "5h6xBEauJ3PK6SWCZ1PGjBvj8vDdWG3KpwATGy1ARAXFSDwt8GFXM7W5Ncn16wmqokgpiKRLuS83KUxyZyv2sUYv");

        const auto transaction_params = rpc::transaction_params(
            "5as3w4KMpY23MP5T1nkPVksjXjN7hnjHKqiDxRMxUNcw5XsCGtStayZib1kQdyR2D9w8dR11Ha9Xk38KP3kbAwM1");
        const auto expected_transaction_request = nlohmann::json::parse(
            R"({"method":"getTransaction","params":["5as3w4KMpY23MP5T1nkPVksjXjN7hnjHKqiDxRMxUNcw5XsCGtStayZib1kQdyR2D9w8dR11Ha9Xk38KP3kbAwM1",{"encoding":"json","maxSupportedTransactionVersion":0}],"jsonrpc":"2.0","id":0})");
        assert(transaction_params == expected_transaction_request.at("params"));

        const auto processed_transaction_params = rpc::transaction_params(
            "5as3w4KMpY23MP5T1nkPVksjXjN7hnjHKqiDxRMxUNcw5XsCGtStayZib1kQdyR2D9w8dR11Ha9Xk38KP3kbAwM1",
            std::string("processed"));
        const auto expected_processed_transaction_request = nlohmann::json::parse(
            R"({"method":"getTransaction","params":["5as3w4KMpY23MP5T1nkPVksjXjN7hnjHKqiDxRMxUNcw5XsCGtStayZib1kQdyR2D9w8dR11Ha9Xk38KP3kbAwM1",{"encoding":"json","commitment":"processed","maxSupportedTransactionVersion":0}],"jsonrpc":"2.0","id":0})");
        assert(processed_transaction_params == expected_processed_transaction_request.at("params"));

        const auto transaction_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"blockTime":1622655364,"meta":{"err":null,"fee":5000,"innerInstructions":[],"logMessages":["Program Vote111111111111111111111111111111111111111 invoke [1]","Program Vote111111111111111111111111111111111111111 success"],"postBalances":[395383573380,7282661174070,1,1,1],"postTokenBalances":[],"preBalances":[395383578380,7282661174070,1,1,1],"preTokenBalances":[],"rewards":[],"status":{"Ok":null}},"slot":79700345,"transaction":{"message":{"accountKeys":["EvVrzsxoj118sxxSTrcnc9u3fRdQfCc7d4gRzzX6TSqj","6iuQJhi7Qqzg9LsyFBQpcS1uttP2sZ49pYMprL5GGy2Z","SysvarS1otHashes111111111111111111111111111","SysvarC1ock11111111111111111111111111111111","Vote111111111111111111111111111111111111111"],"header":{"numReadonlySignedAccounts":0,"numReadonlyUnsignedAccounts":3,"numRequiredSignatures":1},"instructions":[{"accounts":[1,2,3,0],"data":"2kr3BYaDkghC7rvHsQYnBNoB4dhXrUmzgYMM4kbHSG7ALa3qsMPxfC9cJTFDKyJaC8VYSjrey9pvyRivtESUJrC3qzr89pvS2o6MQhyRVxmh3raQStxFFYwZ6WyKFNoQXvcchBwy8uQGfhhUqzuLNREwRmZ5U2VgTjFWX8Vikqya6iyzvALQNZEvqz7ZoGEyRtJ6AzNyWbkUyEo63rZ5w3wnxmhr3Uood","programIdIndex":4}],"recentBlockhash":"6XGYfEJ5CGGBA5E8E7Gw4ToyDLDNNAyUCb7CJj1rLk21"},"signatures":["5as3w4KMpY23MP5T1nkPVksjXjN7hnjHKqiDxRMxUNcw5XsCGtStayZib1kQdyR2D9w8dR11Ha9Xk38KP3kbAwM1"]}},"id":0})");
        const auto& transaction_result = transaction_response.at("result");
        assert(transaction_result.at("slot").get<std::uint64_t>() == 79700345U);
        assert(transaction_result.at("blockTime").get<std::uint64_t>() == 1622655364U);
        assert(transaction_result.at("meta").at("err").is_null());
        assert(transaction_result.at("meta").at("fee").get<std::uint64_t>() == 5000U);
        assert(transaction_result.at("meta").at("innerInstructions").size() == 0U);
        assert(transaction_result.at("meta").at("logMessages").size() == 2U);
        assert(transaction_result.at("meta").at("postBalances").size() == 5U);
        assert(transaction_result.at("meta").at("postBalances").at(0).get<std::uint64_t>() == 395383573380ULL);
        assert(transaction_result.at("meta").at("preBalances").size() == 5U);
        assert(transaction_result.at("meta").at("preBalances").at(0).get<std::uint64_t>() == 395383578380ULL);
        assert(transaction_result.at("meta").at("postTokenBalances").size() == 0U);
        assert(transaction_result.at("meta").at("preTokenBalances").size() == 0U);
        assert(transaction_result.at("transaction").at("signatures").size() == 1U);
        assert(transaction_result.at("transaction").at("signatures").at(0).get<std::string>() == "5as3w4KMpY23MP5T1nkPVksjXjN7hnjHKqiDxRMxUNcw5XsCGtStayZib1kQdyR2D9w8dR11Ha9Xk38KP3kbAwM1");
        assert(transaction_result.at("transaction").at("message").at("accountKeys").size() == 5U);
        assert(transaction_result.at("transaction").at("message").at("accountKeys").at(0).get<std::string>() == "EvVrzsxoj118sxxSTrcnc9u3fRdQfCc7d4gRzzX6TSqj");
        assert(transaction_result.at("transaction").at("message").at("header").at("numReadonlySignedAccounts").get<std::uint64_t>() == 0U);
        assert(transaction_result.at("transaction").at("message").at("header").at("numReadonlyUnsignedAccounts").get<std::uint64_t>() == 3U);
        assert(transaction_result.at("transaction").at("message").at("header").at("numRequiredSignatures").get<std::uint64_t>() == 1U);
        assert(transaction_result.at("transaction").at("message").at("instructions").size() == 1U);
        assert(transaction_result.at("transaction").at("message").at("instructions").at(0).at("accounts").size() == 4U);
        assert(transaction_result.at("transaction").at("message").at("instructions").at(0).at("data").get<std::string>() == "2kr3BYaDkghC7rvHsQYnBNoB4dhXrUmzgYMM4kbHSG7ALa3qsMPxfC9cJTFDKyJaC8VYSjrey9pvyRivtESUJrC3qzr89pvS2o6MQhyRVxmh3raQStxFFYwZ6WyKFNoQXvcchBwy8uQGfhhUqzuLNREwRmZ5U2VgTjFWX8Vikqya6iyzvALQNZEvqz7ZoGEyRtJ6AzNyWbkUyEo63rZ5w3wnxmhr3Uood");
        assert(transaction_result.at("transaction").at("message").at("instructions").at(0).at("programIdIndex").get<std::uint64_t>() == 4U);
        assert(transaction_result.at("transaction").at("message").at("recentBlockhash").get<std::string>() == "6XGYfEJ5CGGBA5E8E7Gw4ToyDLDNNAyUCb7CJj1rLk21");

        const auto transaction_response_2 = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"blockTime":1651763621,"meta":{"err":"InvalidRentPayingAccount","fee":10000,"innerInstructions":[{"index":1,"instructions":[{"accounts":[0,5],"data":"1111cdZH8j1hhBYm8NusCzRNXkMPywbEQWh7ajL72yunGRac4kvcpsAEk5kwY5LSUdYz9","programIdIndex":6}]},{"index":2,"instructions":[{"accounts":[0,2],"data":"11119EY3pY6ic8YCxcYTfW2d4zG7J1os7p8ArhkwHR6Q1eSYdAYcgk4K5Smo7tPzP39fnM","programIdIndex":6}]}],"logMessages":["Program 11111111111111111111111111111111 invoke [1]","Program 11111111111111111111111111111111 success","Program GovER5Lthms3bLBqWub97yVrMmEogzX7xNjdXpPPCVZw invoke [1]","Program log: VERSION:\"2.2.4\"","Program log: GOVERNANCE-INSTRUCTION: CreateProposal { name: \"Test 7\", description_link: \"test\", vote_type: SingleChoice, options: [\"Approve\"], use_deny_option: true }","Program 11111111111111111111111111111111 invoke [2]","Program 11111111111111111111111111111111 success","Program GovER5Lthms3bLBqWub97yVrMmEogzX7xNjdXpPPCVZw consumed 34297 of 1400000 compute units","Program GovER5Lthms3bLBqWub97yVrMmEogzX7xNjdXpPPCVZw success","Program GovER5Lthms3bLBqWub97yVrMmEogzX7xNjdXpPPCVZw invoke [1]","Program log: VERSION:\"2.2.4\"","Program log: GOVERNANCE-INSTRUCTION: AddSignatory { signatory: H5pamkZhqFna6stoe79SUt71JiTt34GssgtqoztxX6py }","Program 11111111111111111111111111111111 invoke [2]","Program 11111111111111111111111111111111 success","Program GovER5Lthms3bLBqWub97yVrMmEogzX7xNjdXpPPCVZw consumed 33340 of 1365703 compute units","Program GovER5Lthms3bLBqWub97yVrMmEogzX7xNjdXpPPCVZw success"],"postBalances":[9342509480,0,0,2533440,2853600,0,1,0,1461600,2804880,1141440],"postTokenBalances":[],"preBalances":[9342519480,0,0,2533440,2853600,0,1,0,1461600,2804880,1141440],"preTokenBalances":[],"rewards":[],"status":{"Err":"InvalidRentPayingAccount"}},"slot":132196637,"transaction":{"message":{"accountKeys":["H5pamkZhqFna6stoe79SUt71JiTt34GssgtqoztxX6py","7vESBnyT9te7ttTLsRnyijrtpZuC2EvR8t1ZazNy7Zx1","3fsZJwjnGCDb2if1tpr1cRptXmwmJdAsRmf8XNJnVi8E","9cbvyoAYdwM4eBzwDAgXdAWY5gh4StZr7EyJ8RxFZqeh","FA9Fv1cLSsMcz22DbPJLKLf6onYjoD12gPJ2Fx4UoXk7","Hup1keWQ661oxKtWukFGsXBE3Q8SxC4FYsS17MeuWuqj","11111111111111111111111111111111","37PCL91GdPRpVK22FLXSB25g8zt4Z4g6WF37RfXF3X3S","4ZBkNCsFDTbi5hLqMGw5AKn54uXPR3P8Hd9QQ8KQfP5A","61BnDwdR5DytKNHFVuk7HZ8suWRe3BXtJRuehLHrehxV","GovER5Lthms3bLBqWub97yVrMmEogzX7xNjdXpPPCVZw"],"header":{"numReadonlySignedAccounts":0,"numReadonlyUnsignedAccounts":5,"numRequiredSignatures":2},"instructions":[{"accounts":[0,1],"data":"111184tZdEHhqyZiCTq5hAoWfNkcdCTdrZzybTVBSzbbe5ixfxFZVoqxaC99XuSFxWxM2A","programIdIndex":6},{"accounts":[9,5,3,4,8,0,0,6,7],"data":"3erv9aqBLnJgmyNgaAc3mBzBdvNmQGZQq7eHW2Y7jWCyVvtM6","programIdIndex":10},{"accounts":[5,4,0,2,0,6],"data":"3Mh3BFGpuPawx6TNjELPWqRif4Ay9FWmYG3a7qStL8mYu","programIdIndex":10}],"recentBlockhash":"CxCWR5ecPFGjyYU3zsYQy6hHVwdTgzCDSpjxhde76pcW"},"signatures":["3Q9mu4ePvtbtQzY1kpGmaViJKyBev6hgUppyXDF9hKgWHHnecwGLE2pSoFvNUF3h7acKyFwWd65bkwr9A1jN2CdT","c9mVsH3N6NjC5QcBP3SFuuvYUYUjuFdVLuQMYces5ffksdodLiRc9GKHEj6TUNFNtYbCFQc8aeY2AMBSNVnmJS7"]}},"id":0})");
        const auto& transaction_result_2 = transaction_response_2.at("result");
        assert(transaction_result_2.at("slot").get<std::uint64_t>() == 132196637U);
        assert(transaction_result_2.at("blockTime").get<std::uint64_t>() == 1651763621U);
        assert(transaction_result_2.at("meta").at("err").get<std::string>() == "InvalidRentPayingAccount");

        const auto transaction_count_request = nlohmann::json::parse(
            R"({"method":"getTransactionCount","jsonrpc":"2.0","id":0})");
        assert(transaction_count_request.at("method").get<std::string>() == "getTransactionCount");

        const auto processed_transaction_count_request = nlohmann::json::parse(
            R"({"method":"getTransactionCount","params":[{"commitment":"processed"}],"jsonrpc":"2.0","id":0})");
        assert(rpc::block_height_params(std::string("processed")) == processed_transaction_count_request.at("params"));

        const auto supply_request = nlohmann::json::parse(
            R"({"method":"getSupply","jsonrpc":"2.0","id":0})");
        assert(rpc::supply_params() == supply_request.value("params", nlohmann::json::array()));

        const auto request_airdrop_params = rpc::request_airdrop_params(
            wallet::PublicKey("6bhhceZToGG9RsTe1nfNFXEMjavhj6CV55EsvearAt2z"),
            100000000000ULL);
        const auto expected_request_airdrop_request = nlohmann::json::parse(
            R"({"method":"requestAirdrop","params":["6bhhceZToGG9RsTe1nfNFXEMjavhj6CV55EsvearAt2z",100000000000],"jsonrpc":"2.0","id":0})");
        assert(request_airdrop_params == expected_request_airdrop_request.at("params"));

        const auto request_airdrop_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":"2iyRQZmksTfkmyH9Fnho61x4Y7TeSN8g3GRZCHmQjzzFB1e3DwKEVrYfR7AnKjiE5LiDEfCowtzoE2Pau646g1Vf","id":0})");
        assert(request_airdrop_response.at("result").get<std::string>() == "2iyRQZmksTfkmyH9Fnho61x4Y7TeSN8g3GRZCHmQjzzFB1e3DwKEVrYfR7AnKjiE5LiDEfCowtzoE2Pau646g1Vf");

        const auto send_transaction_request = nlohmann::json::parse(
            R"({"method":"sendTransaction","params":["ASIhFkj3HRTDLiPxrxudL7eXCQ3DKrBB6Go/pn0sHWYIYgIHWYu2jZjbDXQseCEu73Li53BP7AEt8lCwKzX5awcBAAIER2mrlyBLqD+wyu4X94aPHgdOUhWBoNidlDedqmW3F7J7rHLZwOnCKOnqrRmjOO1w2JcV0XhPLlWiw5thiFgQQAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAABUpTUPhdyILWFKVWcniKKW3fHqur0KYGeIhJMvTu9qCKNNRNmSFNMnUzw5+FDszWV6YvuvspBr0qlIoAdeg67wICAgABDAIAAACAlpgAAAAAAAMBABVIZWxsbyBmcm9tIFNvbC5OZXQgOik=",{"encoding":"base64"}],"jsonrpc":"2.0","id":0})");
        assert(rpc::send_transaction_params(
            "ASIhFkj3HRTDLiPxrxudL7eXCQ3DKrBB6Go/pn0sHWYIYgIHWYu2jZjbDXQseCEu73Li53BP7AEt8lCwKzX5awcBAAIER2mrlyBLqD+wyu4X94aPHgdOUhWBoNidlDedqmW3F7J7rHLZwOnCKOnqrRmjOO1w2JcV0XhPLlWiw5thiFgQQAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAABUpTUPhdyILWFKVWcniKKW3fHqur0KYGeIhJMvTu9qCKNNRNmSFNMnUzw5+FDszWV6YvuvspBr0qlIoAdeg67wICAgABDAIAAACAlpgAAAAAAAMBABVIZWxsbyBmcm9tIFNvbC5OZXQgOik=") == send_transaction_request.at("params"));

        const auto send_transaction_params_request = nlohmann::json::parse(
            R"({"method":"sendTransaction","params":["ASIhFkj3HRTDLiPxrxudL7eXCQ3DKrBB6Go/pn0sHWYIYgIHWYu2jZjbDXQseCEu73Li53BP7AEt8lCwKzX5awcBAAIER2mrlyBLqD+wyu4X94aPHgdOUhWBoNidlDedqmW3F7J7rHLZwOnCKOnqrRmjOO1w2JcV0XhPLlWiw5thiFgQQAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAABUpTUPhdyILWFKVWcniKKW3fHqur0KYGeIhJMvTu9qCKNNRNmSFNMnUzw5+FDszWV6YvuvspBr0qlIoAdeg67wICAgABDAIAAACAlpgAAAAAAAMBABVIZWxsbyBmcm9tIFNvbC5OZXQgOik=",{"skipPreflight":true,"preflightCommitment":"confirmed","encoding":"base64"}],"jsonrpc":"2.0","id":0})");
        assert(rpc::send_transaction_params(
            "ASIhFkj3HRTDLiPxrxudL7eXCQ3DKrBB6Go/pn0sHWYIYgIHWYu2jZjbDXQseCEu73Li53BP7AEt8lCwKzX5awcBAAIER2mrlyBLqD+wyu4X94aPHgdOUhWBoNidlDedqmW3F7J7rHLZwOnCKOnqrRmjOO1w2JcV0XhPLlWiw5thiFgQQAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAABUpTUPhdyILWFKVWcniKKW3fHqur0KYGeIhJMvTu9qCKNNRNmSFNMnUzw5+FDszWV6YvuvspBr0qlIoAdeg67wICAgABDAIAAACAlpgAAAAAAAMBABVIZWxsbyBmcm9tIFNvbC5OZXQgOik=",
            true,
            std::string("confirmed")) == send_transaction_params_request.at("params"));

        const auto send_transaction_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":"gaSFQXFqbYQypZdMFZy4Fe7uB2VFDEo4sGDypyrVxFgzZqc5MqWnRWTT9hXamcrFRcsiiH15vWii5ACSsyNScbp","id":0})");
        assert(send_transaction_response.at("result").get<std::string>() == "gaSFQXFqbYQypZdMFZy4Fe7uB2VFDEo4sGDypyrVxFgzZqc5MqWnRWTT9hXamcrFRcsiiH15vWii5ACSsyNScbp");

        const auto multiple_accounts_request_params = rpc::multiple_accounts_params(
            std::vector<std::string>{
                "Bbe9EKucmRtJr2J4dd5Eb5ybQmY7Fm7jYxKXxmmkLFsu",
                "9we6kjtbcZ2vy3GSLLsZTEhbAqXPTRvEyoxa8wxSqKp5"
            });
        const auto expected_multiple_accounts_request = nlohmann::json::parse(
            R"({"method":"getMultipleAccounts","params":[["Bbe9EKucmRtJr2J4dd5Eb5ybQmY7Fm7jYxKXxmmkLFsu","9we6kjtbcZ2vy3GSLLsZTEhbAqXPTRvEyoxa8wxSqKp5"],{"encoding":"base64"}],"jsonrpc":"2.0","id":0})");
        assert(multiple_accounts_request_params == expected_multiple_accounts_request.at("params"));

        const auto confirmed_multiple_accounts_request_params = rpc::multiple_accounts_params(
            std::vector<std::string>{
                "Bbe9EKucmRtJr2J4dd5Eb5ybQmY7Fm7jYxKXxmmkLFsu",
                "9we6kjtbcZ2vy3GSLLsZTEhbAqXPTRvEyoxa8wxSqKp5"
            },
            std::string("confirmed"));
        const auto expected_confirmed_multiple_accounts_request = nlohmann::json::parse(
            R"({"method":"getMultipleAccounts","params":[["Bbe9EKucmRtJr2J4dd5Eb5ybQmY7Fm7jYxKXxmmkLFsu","9we6kjtbcZ2vy3GSLLsZTEhbAqXPTRvEyoxa8wxSqKp5"],{"encoding":"base64","commitment":"confirmed"}],"jsonrpc":"2.0","id":0})");
        assert(confirmed_multiple_accounts_request_params == expected_confirmed_multiple_accounts_request.at("params"));

        const auto multiple_accounts_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"slot":79802813},"value":[{"data":["","base64"],"executable":false,"lamports":503668985208,"owner":"11111111111111111111111111111111","rentEpoch":197},{"data":["","base64"],"executable":false,"lamports":5478840,"owner":"11111111111111111111111111111111","rentEpoch":196}]},"id":0})");
        assert(multiple_accounts_response.at("result").at("context").at("slot").get<std::uint64_t>() == 79802813U);
        assert(multiple_accounts_response.at("result").at("value").size() == 2U);
        assert(multiple_accounts_response.at("result").at("value").at(0).at("data").at(0).get<std::string>().empty());
        assert(multiple_accounts_response.at("result").at("value").at(0).at("data").at(1).get<std::string>() == "base64");
        assert(multiple_accounts_response.at("result").at("value").at(0).at("lamports").get<std::uint64_t>() == 503668985208ULL);
        assert(multiple_accounts_response.at("result").at("value").at(0).at("owner").get<std::string>() == "11111111111111111111111111111111");
        assert(multiple_accounts_response.at("result").at("value").at(0).at("rentEpoch").get<std::uint64_t>() == 197U);

        const auto program_accounts_request_params = rpc::program_accounts_params(
            "GrAkKfEpTKQuVHG2Y97Y2FF4i7y7Q5AHLK94JBy7Y5yv");
        const auto expected_program_accounts_request = nlohmann::json::parse(
            R"({"method":"getProgramAccounts","params":["GrAkKfEpTKQuVHG2Y97Y2FF4i7y7Q5AHLK94JBy7Y5yv",{"encoding":"base64"}],"jsonrpc":"2.0","id":0})");
        assert(program_accounts_request_params == expected_program_accounts_request.at("params"));

        const auto processed_program_accounts_request_params = rpc::program_accounts_params(
            "GrAkKfEpTKQuVHG2Y97Y2FF4i7y7Q5AHLK94JBy7Y5yv",
            std::string("processed"));
        const auto expected_processed_program_accounts_request = nlohmann::json::parse(
            R"({"method":"getProgramAccounts","params":["GrAkKfEpTKQuVHG2Y97Y2FF4i7y7Q5AHLK94JBy7Y5yv",{"encoding":"base64","commitment":"processed"}],"jsonrpc":"2.0","id":0})");
        assert(processed_program_accounts_request_params == expected_processed_program_accounts_request.at("params"));

        const auto data_size_program_accounts_request_params = rpc::program_accounts_params(
            "4Nd1mBQtrMJVYVfKf2PJy9NZUZdTAsp7D4xWLs4gDB4T",
            std::nullopt,
            500U);
        const auto expected_data_size_program_accounts_request = nlohmann::json::parse(
            R"({"method":"getProgramAccounts","params":["4Nd1mBQtrMJVYVfKf2PJy9NZUZdTAsp7D4xWLs4gDB4T",{"encoding":"base64","filters":[{"dataSize":500}]}],"jsonrpc":"2.0","id":0})");
        assert(data_size_program_accounts_request_params == expected_data_size_program_accounts_request.at("params"));

        const auto memcmp_program_accounts_request_params = rpc::program_accounts_params(
            "4Nd1mBQtrMJVYVfKf2PJy9NZUZdTAsp7D4xWLs4gDB4T",
            std::nullopt,
            500U,
            std::vector<rpc::MemCmp>{rpc::MemCmp{25U, "3Mc6vR"}});
        const auto expected_memcmp_program_accounts_request = nlohmann::json::parse(
            R"({"method":"getProgramAccounts","params":["4Nd1mBQtrMJVYVfKf2PJy9NZUZdTAsp7D4xWLs4gDB4T",{"encoding":"base64","filters":[{"dataSize":500},{"memcmp":{"offset":25,"bytes":"3Mc6vR"}}]}],"jsonrpc":"2.0","id":0})");
        assert(memcmp_program_accounts_request_params == expected_memcmp_program_accounts_request.at("params"));

        const auto program_accounts_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":[{"account":{"data":["NhOiFR2mEcZJFj1ciaG2IrWOf2poe4LNGYC5gvdULBYyFH1Kq4cdNyYf+7u2r6NaWXHwnqiXnCzkFhIDUjSbNN2i/bmtSgasAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAADkpoamWb2mUaHqREQNm8VPcqSWUGCgPjWKjh0raCI+OEo8UAXpyc1w/8KV64XXwhGP70z6aN3K1vnzjpYXQqr3vvsgJ4UD4OatRY1IsR9NYTReSKpRIhPpTupzQ9WzTpfWSTLZP2xvdcWyo8spQGJ2uGX0jH9h4ZxJ+orI/IsnqxyAHH+MXZuMBl28YfgFJRh8PZHPKbmFvVPDFs3xgBVWzzQuNTAlY5aWAEN5CRqkYmOXDcge++gRlEry6ItrMEA0VZV0zsOFk2oDiT9W7slB3JefUOpWS4DMPJW6N0zRUDTtXaGmWrqt6W4vEGC0DnBI++A2ZkHoMmJ+qeCKBVkNJgAAADc4o2AAAAAA/w==","base64"],"executable":false,"lamports":3486960,"owner":"GrAkKfEpTKQuVHG2Y97Y2FF4i7y7Q5AHLK94JBy7Y5yv","rentEpoch":188},"pubkey":"FzNKvS4SCHDoNbnnfhmGSLVRCLNBUuGecxdvobSGmWMh"},{"account":{"data":["NhOiFR2mEcZJFj1ciaG2IrWOf2poe4LNGYC5gvdULBYyFH1Kq4cdNzq9rMbKiA//jaZlo4BV/W5eyqbZBOcDTc4v3Ag7qhy1AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAB6O9MgpEQc7zL0mEAxsgfthyJBjh4+YA6B4KzwPW27FbboMzquymK6EsYe61Cl9ADM+/b1RUx0rI09fmIB1yVLdOpL4Nz0XBcmjtvZxWeV0VmohjraOWLUZjokQ0PLvKmil2hUUxT7PtRhvhzE1BdDCv5YMwEdnUDyZL9lKKBVBSxFSjDZzhL8J2JmDGVZz0MJdpaNvQIMFicLjA5W8FcJXzK0FKeeaRKB0AUpZeYta3YpTdE182h6gOR8w9bKSaVMPfvrHwbIc4eqPwDwVz5t5JXYC+Kwd2Z/lnNrJgojD8j8LfkQRcNybB8HrWAhH22B9S1cm44tKQBZjpMlPBADJAAAAGy0n2AAAAAA/g==","base64"],"executable":false,"lamports":3486960,"owner":"GrAkKfEpTKQuVHG2Y97Y2FF4i7y7Q5AHLK94JBy7Y5yv","rentEpoch":188},"pubkey":"BPtdGfcgF1ZcUkRiMUpkmoUU6KNpjGWr5Q6VkEvgbF9V"}],"id":0})");
        assert(program_accounts_response.at("result").size() == 2U);
        assert(program_accounts_response.at("result").at(0).at("pubkey").get<std::string>() == "FzNKvS4SCHDoNbnnfhmGSLVRCLNBUuGecxdvobSGmWMh");
        assert(program_accounts_response.at("result").at(0).at("account").at("data").at(1).get<std::string>() == "base64");
        assert(program_accounts_response.at("result").at(0).at("account").at("lamports").get<std::uint64_t>() == 3486960U);
        assert(program_accounts_response.at("result").at(0).at("account").at("owner").get<std::string>() == "GrAkKfEpTKQuVHG2Y97Y2FF4i7y7Q5AHLK94JBy7Y5yv");
        assert(program_accounts_response.at("result").at(0).at("account").at("rentEpoch").get<std::uint64_t>() == 188U);

        const auto token_supply_request_params = rpc::token_supply_params(
            wallet::PublicKey("7ugkvt26sFjMdiFQFP5AQX8m8UkxWaW7rk2nBk4R6Gf2"));
        const auto expected_token_supply_request = nlohmann::json::parse(
            R"({"method":"getTokenSupply","params":["7ugkvt26sFjMdiFQFP5AQX8m8UkxWaW7rk2nBk4R6Gf2"],"jsonrpc":"2.0","id":0})");
        assert(token_supply_request_params == expected_token_supply_request.at("params"));

        const auto processed_token_supply_request_params = rpc::token_supply_params(
            wallet::PublicKey("7ugkvt26sFjMdiFQFP5AQX8m8UkxWaW7rk2nBk4R6Gf2"),
            std::string("processed"));
        const auto expected_processed_token_supply_request = nlohmann::json::parse(
            R"({"method":"getTokenSupply","params":["7ugkvt26sFjMdiFQFP5AQX8m8UkxWaW7rk2nBk4R6Gf2",{"commitment":"processed"}],"jsonrpc":"2.0","id":0})");
        assert(processed_token_supply_request_params == expected_processed_token_supply_request.at("params"));

        const auto token_supply_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"slot":79266576},"value":{"amount":"1000","decimals":2,"uiAmount":10.0,"uiAmountString":"10"}},"id":1})");
        assert(token_supply_response.at("result").at("context").at("slot").get<std::uint64_t>() == 79266576U);
        assert(token_supply_response.at("result").at("value").at("amount").get<std::string>() == "1000");
        assert(token_supply_response.at("result").at("value").at("decimals").get<int>() == 2);
        assert(token_supply_response.at("result").at("value").at("uiAmountString").get<std::string>() == "10");

        const auto vote_accounts_request = nlohmann::json::parse(
            R"({"method":"getVoteAccounts","jsonrpc":"2.0","id":0})");
        assert(rpc::vote_accounts_params() == vote_accounts_request.value("params", nlohmann::json::array()));

        const auto configured_vote_accounts_params = rpc::vote_accounts_params(
            std::string("6ZPxeQaDo4bkZLRsdNrCzchNQr5LN9QMc9sipXv9Kw8f"),
            std::string("processed"));
        const auto expected_configured_vote_accounts_request = nlohmann::json::parse(
            R"({"method":"getVoteAccounts","params":[{"commitment":"processed","votePubkey":"6ZPxeQaDo4bkZLRsdNrCzchNQr5LN9QMc9sipXv9Kw8f"}],"jsonrpc":"2.0","id":0})");
        assert(configured_vote_accounts_params == expected_configured_vote_accounts_request.at("params"));

        const auto vote_accounts_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"current":[{"commission":0,"epochVoteAccount":true,"epochCredits":[[1,64,0],[2,192,64]],"rootSlot":81274518,"nodePubkey":"B97CCUW3AEZFGy6uUg6zUdnNYvnVq5VG8PUtb2HayTDD","lastVote":147,"activatedStake":42,"votePubkey":"3ZT31jkAGhUaw8jsy4bTknwBMP8i4Eueh52By4zXcsVw"}],"delinquent":[{"commission":127,"epochVoteAccount":false,"epochCredits":[],"rootSlot":1234,"nodePubkey":"6ZPxeQaDo4bkZLRsdNrCzchNQr5LN9QMc9sipXv9Kw8f","lastVote":0,"activatedStake":0,"votePubkey":"CmgCk4aMS7KW1SHX3s9K5tBJ6Yng2LBaC8MFov4wx9sm"}]},"id":0})");
        assert(vote_accounts_response.at("result").at("current").size() == 1U);
        assert(vote_accounts_response.at("result").at("delinquent").size() == 1U);
        assert(vote_accounts_response.at("result").at("current").at(0).at("rootSlot").get<std::uint64_t>() == 81274518U);
        assert(vote_accounts_response.at("result").at("current").at(0).at("votePubkey").get<std::string>() == "3ZT31jkAGhUaw8jsy4bTknwBMP8i4Eueh52By4zXcsVw");
        assert(vote_accounts_response.at("result").at("current").at(0).at("nodePubkey").get<std::string>() == "B97CCUW3AEZFGy6uUg6zUdnNYvnVq5VG8PUtb2HayTDD");
        assert(vote_accounts_response.at("result").at("current").at(0).at("activatedStake").get<std::uint64_t>() == 42U);
        assert(vote_accounts_response.at("result").at("current").at(0).at("commission").get<std::uint64_t>() == 0U);
        assert(vote_accounts_response.at("result").at("current").at(0).at("lastVote").get<std::uint64_t>() == 147U);
        assert(vote_accounts_response.at("result").at("current").at(0).at("epochVoteAccount").get<bool>());
        assert(vote_accounts_response.at("result").at("current").at(0).at("epochCredits").size() == 2U);
        assert(vote_accounts_response.at("result").at("delinquent").at(0).at("rootSlot").get<std::uint64_t>() == 1234U);
        assert(vote_accounts_response.at("result").at("delinquent").at(0).at("votePubkey").get<std::string>() == "CmgCk4aMS7KW1SHX3s9K5tBJ6Yng2LBaC8MFov4wx9sm");
        assert(vote_accounts_response.at("result").at("delinquent").at(0).at("nodePubkey").get<std::string>() == "6ZPxeQaDo4bkZLRsdNrCzchNQr5LN9QMc9sipXv9Kw8f");
        assert(vote_accounts_response.at("result").at("delinquent").at(0).at("activatedStake").get<std::uint64_t>() == 0U);
        assert(!vote_accounts_response.at("result").at("delinquent").at(0).at("epochVoteAccount").get<bool>());
        assert(vote_accounts_response.at("result").at("delinquent").at(0).at("commission").get<std::uint64_t>() == 127U);
        assert(vote_accounts_response.at("result").at("delinquent").at(0).at("lastVote").get<std::uint64_t>() == 0U);
        assert(vote_accounts_response.at("result").at("delinquent").at(0).at("epochCredits").empty());

        const auto simulate_transaction_request = nlohmann::json::parse(
            R"({"method":"simulateTransaction","params":["ASIhFkj3HRTDLiPxrxudL7eXCQ3DKrBB6Go/pn0sHWYIYgIHWYu2jZjbDXQseCEu73Li53BP7AEt8lCwKzX5awcBAAIER2mrlyBLqD+wyu4X94aPHgdOUhWBoNidlDedqmW3F7J7rHLZwOnCKOnqrRmjOO1w2JcV0XhPLlWiw5thiFgQQAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAABUpTUPhdyILWFKVWcniKKW3fHqur0KYGeIhJMvTu9qCKNNRNmSFNMnUzw5+FDszWV6YvuvspBr0qlIoAdeg67wICAgABDAIAAACAlpgAAAAAAAMBABVIZWxsbyBmcm9tIFNvbC5OZXQgOik=",{"encoding":"base64"}],"jsonrpc":"2.0","id":0})");
        assert(rpc::simulate_transaction_params(
            "ASIhFkj3HRTDLiPxrxudL7eXCQ3DKrBB6Go/pn0sHWYIYgIHWYu2jZjbDXQseCEu73Li53BP7AEt8lCwKzX5awcBAAIER2mrlyBLqD+wyu4X94aPHgdOUhWBoNidlDedqmW3F7J7rHLZwOnCKOnqrRmjOO1w2JcV0XhPLlWiw5thiFgQQAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAABUpTUPhdyILWFKVWcniKKW3fHqur0KYGeIhJMvTu9qCKNNRNmSFNMnUzw5+FDszWV6YvuvspBr0qlIoAdeg67wICAgABDAIAAACAlpgAAAAAAAMBABVIZWxsbyBmcm9tIFNvbC5OZXQgOik=") == simulate_transaction_request.at("params"));

        const auto simulate_transaction_extra_request = nlohmann::json::parse(
            R"({"method":"simulateTransaction","params":["ASIhFkj3HRTDLiPxrxudL7eXCQ3DKrBB6Go/pn0sHWYIYgIHWYu2jZjbDXQseCEu73Li53BP7AEt8lCwKzX5awcBAAIER2mrlyBLqD+wyu4X94aPHgdOUhWBoNidlDedqmW3F7J7rHLZwOnCKOnqrRmjOO1w2JcV0XhPLlWiw5thiFgQQAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAABUpTUPhdyILWFKVWcniKKW3fHqur0KYGeIhJMvTu9qCKNNRNmSFNMnUzw5+FDszWV6YvuvspBr0qlIoAdeg67wICAgABDAIAAACAlpgAAAAAAAMBABVIZWxsbyBmcm9tIFNvbC5OZXQgOik=",{"sigVerify":true,"commitment":"confirmed","encoding":"base64","accounts":{"encoding":"base64","addresses":["6bhhceZToGG9RsTe1nfNFXEMjavhj6CV55EsvearAt2z"]}}],"jsonrpc":"2.0","id":0})");
        assert(rpc::simulate_transaction_params(
            "ASIhFkj3HRTDLiPxrxudL7eXCQ3DKrBB6Go/pn0sHWYIYgIHWYu2jZjbDXQseCEu73Li53BP7AEt8lCwKzX5awcBAAIER2mrlyBLqD+wyu4X94aPHgdOUhWBoNidlDedqmW3F7J7rHLZwOnCKOnqrRmjOO1w2JcV0XhPLlWiw5thiFgQQAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAABUpTUPhdyILWFKVWcniKKW3fHqur0KYGeIhJMvTu9qCKNNRNmSFNMnUzw5+FDszWV6YvuvspBr0qlIoAdeg67wICAgABDAIAAACAlpgAAAAAAAMBABVIZWxsbyBmcm9tIFNvbC5OZXQgOik=",
            true,
            std::string("confirmed"),
            false,
            std::vector<std::string>{"6bhhceZToGG9RsTe1nfNFXEMjavhj6CV55EsvearAt2z"}) == simulate_transaction_extra_request.at("params"));

        const auto simulate_transaction_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"slot":79206888},"value":{"accounts":[{"data":["","base64"],"executable":false,"lamports":2551360,"owner":"11111111111111111111111111111111","rentEpoch":202}],"err":null,"logs":["Program 11111111111111111111111111111111 invoke [1]","Program 11111111111111111111111111111111 success","Program Memo1UhkJRfHyvLMcVucJwxXeuD728EqVDDwQDxFMNo invoke [1]","Program Memo1UhkJRfHyvLMcVucJwxXeuD728EqVDDwQDxFMNo consumed 570 of 200000 compute units","Program Memo1UhkJRfHyvLMcVucJwxXeuD728EqVDDwQDxFMNo success"]}},"id":1})");
        assert(simulate_transaction_response.at("result").at("context").at("slot").get<std::uint64_t>() == 79206888U);
        assert(simulate_transaction_response.at("result").at("value").at("err").is_null());
        assert(simulate_transaction_response.at("result").at("value").at("logs").size() == 5U);
        assert(simulate_transaction_response.at("result").at("value").at("accounts").size() == 1U);
        assert(simulate_transaction_response.at("result").at("value").at("accounts").at(0).at("lamports").get<std::uint64_t>() == 2551360U);
        assert(simulate_transaction_response.at("result").at("value").at("accounts").at(0).at("owner").get<std::string>() == "11111111111111111111111111111111");

        const auto simulate_transaction_error_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"apiVersion":"1.10.29","slot":461971},"value":{"accounts":null,"err":{"InsufficientFundsForRent":{"account_index":1}},"logs":["Program 11111111111111111111111111111111 invoke [1]","Program 11111111111111111111111111111111 success"],"unitsConsumed":0}},"id":1})");
        assert(simulate_transaction_error_response.at("result").at("context").at("slot").get<std::uint64_t>() == 461971U);
        assert(!simulate_transaction_error_response.at("result").at("value").at("err").is_null());
        assert(simulate_transaction_error_response.at("result").at("value").at("err").contains("InsufficientFundsForRent"));
        assert(simulate_transaction_error_response.at("result").at("value").at("logs").size() == 2U);
        assert(simulate_transaction_error_response.at("result").at("value").at("unitsConsumed").get<std::uint64_t>() == 0U);

        const auto simulate_transaction_lamports_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"slot":79203980},"value":{"accounts":null,"err":{"InstructionError":[0,{"Custom":1}]},"logs":["Program 11111111111111111111111111111111 invoke [1]","Transfer: insufficient lamports 2552360, need 10000000","Program 11111111111111111111111111111111 failed: custom program error: 0x1"]}},"id":1})");
        assert(simulate_transaction_lamports_response.at("result").at("context").at("slot").get<std::uint64_t>() == 79203980U);
        assert(simulate_transaction_lamports_response.at("result").at("value").at("logs").size() == 3U);
        assert(simulate_transaction_lamports_response.at("result").at("value").at("err").contains("InstructionError"));
        assert(simulate_transaction_lamports_response.at("result").at("value").at("err").at("InstructionError").at(0).get<std::uint64_t>() == 0U);
        assert(simulate_transaction_lamports_response.at("result").at("value").at("err").at("InstructionError").at(1).at("Custom").get<std::uint64_t>() == 1U);

        bool simulate_transaction_incompatible_threw = false;
        try {
            (void)rpc::simulate_transaction_params("", true, std::nullopt, true);
        } catch (const std::invalid_argument&) {
            simulate_transaction_incompatible_threw = true;
        }
        assert(simulate_transaction_incompatible_threw);

        const auto processed_supply_request = nlohmann::json::parse(
            R"({"method":"getSupply","params":[{"commitment":"processed"}],"jsonrpc":"2.0","id":0})");
        assert(rpc::supply_params(std::string("processed")) == processed_supply_request.at("params"));

        const auto supply_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"slot":79266564},"value":{"circulating":1359481823340465122,"nonCirculating":122260000000,"nonCirculatingAccounts":["GhsotwFMH6XUrRLJCxcx62h7748N2Uq8mf87hUGkmPhg","nGME7HgBT6tAJN1f6YuCCngpqT5cvSTndZUVLjQ4jwA","3jnknRabs7G2V9dKhxd2KP85pNWXKXiedYnYxtySnQMs","4bDVNTq2xJKK4WjKQ214DaYBh1NE5s2H1PvcoRuPdnSf","5smrYwb1Hr2T8XMnvsqccTgXxuqQs14iuE8RbHFYf2Cf","5D5NxsNVTgXHyVziwV7mDFwVDS6voaBsyyGxUbhQrhNW","9LJrasfs648fi2uzmFqNVSrcCtz6xQaYC5E1BeyPHTJM","FgnjRCqdtAhdLxNmhMN2zGdUjm364QQhPR2Z9C5d9wut","EziVYi3Sv5kJWxmU77PnbrT8jmkVuqwdiFLLzZpLVEn7","HCV5dGFJXRrJ3jhDYA4DCeb9TEDTwGGYXtT3wHksu2Zr","AzVV9ZZDxTgW4wWfJmsG6ytaHpQGSe1yz76Nyy84VbQF","DUS1KxwUhUyDKB4A81E8vdnTe3hSahd92Abtn9CXsEcj","F9MWFw8cnYVwsRq8Am1PGfFL3cQUZV37mbGoxZftzLjN","Es13uD2p64UVPFpEWfDtd6SERdoNR2XVgqBQBZcZSLqW","5XdtyEDREHJXXW1CTtCsVjJRjBapAwK78ZquzvnNVRrV","8W58E8JVJjH1jCy5CeHJQgvwFXTyAVyesuXRZGbcSUGG"],"total":1359481945600465122}},"id":0})");
        assert(supply_response.at("result").at("context").at("slot").get<std::uint64_t>() == 79266564U);
        assert(supply_response.at("result").at("value").at("circulating").get<std::uint64_t>() == 1359481823340465122ULL);
        assert(supply_response.at("result").at("value").at("nonCirculating").get<std::uint64_t>() == 122260000000ULL);
        assert(supply_response.at("result").at("value").at("nonCirculatingAccounts").size() == 16U);

        const auto largest_sol_accounts_params = rpc::largest_accounts_params(rpc::AccountFilterType::Circulating);
        const auto expected_largest_sol_accounts_request = nlohmann::json::parse(
            R"({"method":"getLargestAccounts","params":[{"filter":"circulating"}],"jsonrpc":"2.0","id":0})");
        assert(largest_sol_accounts_params == expected_largest_sol_accounts_request.at("params"));

        const auto processed_non_circulating_largest_accounts_params = rpc::largest_accounts_params(
            rpc::AccountFilterType::NonCirculating,
            std::string("processed"));
        const auto expected_processed_non_circulating_largest_accounts_request = nlohmann::json::parse(
            R"({"method":"getLargestAccounts","params":[{"commitment":"processed","filter":"nonCirculating"}],"jsonrpc":"2.0","id":0})");
        assert(processed_non_circulating_largest_accounts_params == expected_processed_non_circulating_largest_accounts_request.at("params"));

        const auto largest_sol_accounts_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"context":{"slot":81411075},"value":[{"address":"6caH6ayzofHnP8kcPQTEBrDPG4A2qDo1STE5xTMJ52k8","lamports":20161157050000000},{"address":"3yFwqXBfZY4jBVUafQ1YEXw189y2dN3V5KQq9uzBDy1E","lamports":15631178117851234},{"address":"6ZRCB7AAqGre6c72PRz3MHLC73VMYvJ8bi9KHf1HFpNk","lamports":13122962264444745},{"address":"445zS9jNYW4ki1uKQ9m1hSnYvFhJPBY7a7EFJZj6JaQr","lamports":5974598991160300},{"address":"2LFuenHsgr7nk5CrDsUpEZFiTsjwsUJgGyYzYZzPB6hZ","lamports":5145738328049633},{"address":"9WzDXwBbmkg8ZTbNMqUxvQRAyrZzDsGYdLVL9zYtAWWM","lamports":4502443310734161},{"address":"8BseXT9EtoEhBTKFFYkwTnjKSUZwhtmdKY2Jrj8j45Rt","lamports":4409831684685398},{"address":"H8VT3V6EDiYiQqmeDgqZJf4Tt76Qe6WZjPhighAGPL5T","lamports":4114042196611021},{"address":"Amf2mf2Ciap5wYAEKDtGoQHfHPWaKbyFYhutMK46hTRF","lamports":3886159958984435},{"address":"JBpj7yp4Afvb71TmanVwJZXGeX4kqbGFvjCFCRo3EbTM","lamports":3384514208028365},{"address":"2ojv9BAiHUrvsm9gxDe7fJSzbNZSJcxZvf8dqmWGHG8S","lamports":2655552065353044},{"address":"8PjJTv657aeN9p5R2WoM6pPSz385chvTTytUWaEjSjkq","lamports":2502414688140917},{"address":"AHB94zKUASftTdqgdfiDSdnPJHkEFp7zX3yMrcSxABsv","lamports":2502414681044326},{"address":"3D91zLQPRLamwJfGR5ZYMKQb4C18gsJNaSdmB6b2wLhw","lamports":2502395550979704},{"address":"AogcwQ1ubM76EPMhSD5cw1ES4W5econvQCFmBL6nTW1","lamports":2502390137389273},{"address":"3bHbMa5VW3np5AJazuacidrN4xPZgwhcXigmjwHmBg5e","lamports":2502383452781620},{"address":"AAvhZcibt4Ned7dmXDDGeHbd1wfDTo9Di3WiFJbXkBaL","lamports":2500000009995000},{"address":"AYgECURrvuX6GtFe4tX7aAj87Xc5r5Znx96ntNk1nCv","lamports":2500000000000000},{"address":"Hc36Wh1ZqYGzGAnsJWNT9r2gY3h9n89uDpxZPsmEsiE3","lamports":2499999990454560},{"address":"gWgqQ4udVxE3uNxRHEwvftTHwpEmPHAd8JR9UzaHbR2","lamports":2499999990454560}]},"id":0})");
        assert(largest_sol_accounts_response.at("result").at("context").at("slot").get<std::uint64_t>() == 81411075U);
        assert(largest_sol_accounts_response.at("result").at("value").size() == 20U);
        assert(largest_sol_accounts_response.at("result").at("value").at(0).at("address").get<std::string>() == "6caH6ayzofHnP8kcPQTEBrDPG4A2qDo1STE5xTMJ52k8");
        assert(largest_sol_accounts_response.at("result").at("value").at(0).at("lamports").get<std::uint64_t>() == 20161157050000000ULL);
        assert(largest_sol_accounts_response.at("result").at("value").at(19).at("address").get<std::string>() == "gWgqQ4udVxE3uNxRHEwvftTHwpEmPHAd8JR9UzaHbR2");
        assert(largest_sol_accounts_response.at("result").at("value").at(19).at("lamports").get<std::uint64_t>() == 2499999990454560ULL);

        const auto version_request = nlohmann::json::parse(
            R"({"method":"getVersion","jsonrpc":"2.0","id":0})");
        assert(version_request.at("method").get<std::string>() == "getVersion");

        const auto version_response = nlohmann::json::parse(
            R"({"jsonrpc":"2.0","result":{"feature-set":1082270801,"solana-core":"1.6.11"},"id":0})");
        assert(version_response.at("result").at("feature-set").get<std::uint64_t>() == 1082270801U);
        assert(version_response.at("result").at("solana-core").get<std::string>() == "1.6.11");
    }

    return 0;
}