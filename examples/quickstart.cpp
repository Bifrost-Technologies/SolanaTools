#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>
#include <string_view>

#include "../include/solanatools/core/sol.hpp"
#include "../include/solanatools/rpc/client_factory.hpp"
#include "../include/solanatools/wallet/public_key.hpp"

int main() {
    using namespace solanatools;

    const auto log = [](std::string_view message) {
        std::clog << "[quickstart] " << message << '\n';
    };

    log("starting example");

    const char* rpc_url = std::getenv("SOLANA_RPC_URL");
    const std::string wallet_address = "41zCUJsKk6cMB94DDtm99qWmyMZfp4GkAhhuz4xTwePu";

    log("creating rpc client");
    auto rpc = rpc_url != nullptr && rpc_url[0] != '\0'
        ? rpc::make_rpc_client(rpc_url)
        : rpc::make_rpc_client(rpc::Cluster::Mainnet);

    if (rpc_url != nullptr && rpc_url[0] != '\0') {
        std::clog << "[quickstart] using rpc url from SOLANA_RPC_URL: " << rpc_url << '\n';
    } else {
        log("using default mainnet rpc url");
    }

    log("parsing wallet address");
    const wallet::PublicKey account_public_key(wallet_address);

    log("requesting balance");
    const auto balance = rpc->get_balance(account_public_key);
    if (!balance.success) {
        std::cerr << "getBalance failed: " << balance.error->message << '\n';
        return 1;
    }

    std::cout << "wallet: " << wallet_address << '\n';
    std::cout << "balance: " << balance.value << " lamports" << '\n';
    std::cout << "balance: " << std::fixed << std::setprecision(9)
              << core::Sol::from_lamports(balance.value) << " SOL" << '\n';

    log("example completed");
    std::cout << "Press Enter to close...";
    std::cout.flush();
    std::cin.get();
    return 0;
}