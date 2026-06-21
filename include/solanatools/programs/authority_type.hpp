#pragma once

#include <cstdint>

namespace solanatools {
namespace programs {

enum class AuthorityType : std::uint8_t {
    MintTokens = 0,
    FreezeAccount = 1,
    AccountOwner = 2,
    CloseAccount = 3,
};

} // namespace programs
} // namespace solanatools