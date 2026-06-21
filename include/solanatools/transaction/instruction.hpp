#pragma once

#include <cstdint>
#include <vector>

#include "account_meta.hpp"

namespace solanatools {
namespace transaction {

struct TransactionInstruction {
    solanatools::wallet::PublicKey program_id;
    std::vector<AccountMeta> keys;
    std::vector<std::uint8_t> data;
};

} // namespace transaction
} // namespace solanatools