#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "instruction.hpp"

namespace solanatools {
namespace transaction {

struct MessageHeader {
    std::uint8_t required_signatures{0};
    std::uint8_t read_only_signed_accounts{0};
    std::uint8_t read_only_unsigned_accounts{0};
};

class MessageBuilder {
public:
    MessageBuilder& set_fee_payer(const solanatools::wallet::PublicKey& fee_payer);
    MessageBuilder& set_recent_blockhash(std::string recent_blockhash);
    MessageBuilder& add_instruction(TransactionInstruction instruction);

    [[nodiscard]] std::vector<std::uint8_t> build() const;
    [[nodiscard]] std::vector<AccountMeta> ordered_account_metas() const;

private:
    [[nodiscard]] MessageHeader build_header(const std::vector<AccountMeta>& ordered_metas) const;

    std::optional<solanatools::wallet::PublicKey> fee_payer_;
    std::optional<std::string> recent_blockhash_;
    std::vector<TransactionInstruction> instructions_;
};

} // namespace transaction
} // namespace solanatools