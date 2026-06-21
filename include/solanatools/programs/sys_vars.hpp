#pragma once

#include "../wallet/public_key.hpp"

namespace solanatools {
namespace programs {

class SysVars {
public:
    static solanatools::wallet::PublicKey recent_block_hashes() {
        return solanatools::wallet::PublicKey("SysvarRecentB1ockHashes11111111111111111111");
    }

    static solanatools::wallet::PublicKey rent() {
        return solanatools::wallet::PublicKey("SysvarRent111111111111111111111111111111111");
    }

    static solanatools::wallet::PublicKey clock() {
        return solanatools::wallet::PublicKey("SysvarC1ock11111111111111111111111111111111");
    }

    static solanatools::wallet::PublicKey stake_history() {
        return solanatools::wallet::PublicKey("SysvarStakeHistory1111111111111111111111111");
    }

    static solanatools::wallet::PublicKey slot_hashes() {
        return solanatools::wallet::PublicKey("SysvarS1otHashes111111111111111111111111111");
    }

    static solanatools::wallet::PublicKey instructions() {
        return solanatools::wallet::PublicKey("Sysvar1nstructions1111111111111111111111111");
    }
};

} // namespace programs
} // namespace solanatools