#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include <nlohmann/json.hpp>

#include "../wallet/public_key.hpp"

namespace solanatools {
namespace programs {

struct DecodedInstruction {
    solanatools::wallet::PublicKey public_key;
    std::string program_name;
    std::string instruction_name;
    std::unordered_map<std::string, nlohmann::json> values;
    std::vector<DecodedInstruction> inner_instructions;
};

} // namespace programs
} // namespace solanatools