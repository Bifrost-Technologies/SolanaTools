#pragma once

#include "../wallet/public_key.hpp"

namespace solanatools {
namespace transaction {

struct AccountMeta {
    solanatools::wallet::PublicKey public_key;
    bool is_signer{false};
    bool is_writable{false};

    static AccountMeta writable(const solanatools::wallet::PublicKey& key, bool is_signer) {
        return AccountMeta{key, is_signer, true};
    }

    static AccountMeta read_only(const solanatools::wallet::PublicKey& key, bool is_signer) {
        return AccountMeta{key, is_signer, false};
    }
};

} // namespace transaction
} // namespace solanatools