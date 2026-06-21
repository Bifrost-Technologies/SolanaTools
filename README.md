# SolanaTools

SolanaTools is a native C++20 Solana client library focused on the core execution path needed to create keys, build transactions, and talk to JSON-RPC endpoints.

It currently covers:

- wallet accounts, public keys, and base58 secret key import/export
- English BIP39 mnemonic generation and PBKDF2 seed derivation
- Solana-compatible hardened Ed25519 BIP32 wallet derivation
- transaction and message serialization with signing
- JSON-RPC transport for common cluster, account, block, token, and transaction methods
- program helpers for system, memo, compute budget, token, ATA, stake, address lookup table, and other instruction builders
- early instruction decoding support for selected programs

The project is intended as a C++ port of the practical SolanaTools flow: generate or import a wallet, inspect on-chain state, build instructions, sign a transaction, and submit it.

## Status

Implemented now:

- account generation and validation
- private/public key import, export, signing, and verification
- mnemonic and wallet derivation
- transaction builder and wire-format serialization
- a broad JSON-RPC surface including balance, account, block, inflation, leader, token, simulation, and send methods
- instruction builders for common native and SPL-adjacent program flows

Still missing or incomplete:

- websocket subscriptions and streaming RPC
- broader instruction decoding coverage across all programs
- larger higher-level Solana program surfaces such as governance and stake-pool workflows
- packaging and install/export targets for system-wide consumption

## Requirements

- CMake 3.24 or newer
- a C++20 compiler
- network access during configure for FetchContent dependencies when `libsodium`, `cpr`, or `nlohmann_json` are not already available

Dependencies are resolved automatically with CMake:

- `nlohmann_json`
- `cpr`
- `libsodium`

## Build

From the repository root:

```powershell
cmake -S SolanaTools -B build/solana-cpp
cmake --build build/solana-cpp --config Debug
```

Release build:

```powershell
cmake -S SolanaTools -B build/solana-cpp -DCMAKE_BUILD_TYPE=Release
cmake --build build/solana-cpp --config Release
```

Run tests:

```powershell
ctest --test-dir build/solana-cpp --build-config Debug --output-on-failure
```

Useful CMake options:

- `-DSolanaTools_BUILD_EXAMPLES=ON|OFF`
- `-DSolanaTools_BUILD_TESTS=ON|OFF`

## Getting Started

The simplest way to consume the library today is to add it to your own CMake tree and link the `solanatools` target.

```cmake
cmake_minimum_required(VERSION 3.24)
project(my_solana_app LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(external/SolanaTools)

add_executable(my_solana_app src/main.cpp)
target_link_libraries(my_solana_app PRIVATE solanatools)
```

Headers are exposed from `include/solanatools`, so application code should include them like this:

```cpp
#include <solanatools/rpc/client_factory.hpp>
#include <solanatools/wallet/account.hpp>
```

## Quickstart

The repository ships a runnable example at `examples/quickstart.cpp` and builds it as the `solanatools_quickstart` target.

Build and run it:

```powershell
cmake --build build/solana-cpp --config Debug --target solanatools_quickstart
.\build\solana-cpp\Debug\solanatools_quickstart.exe
```

To point the example at a custom endpoint, set `SOLANA_RPC_URL` before launching it:

```powershell
$env:SOLANA_RPC_URL = "https://api.mainnet-beta.solana.com"
.\build\solana-cpp\Debug\solanatools_quickstart.exe
```

What the example does:

- creates an RPC client
- parses a public key
- fetches the account balance
- prints lamports and SOL

Equivalent minimal code:

```cpp
#include <iomanip>
#include <iostream>

#include <solanatools/core/sol.hpp>
#include <solanatools/rpc/client_factory.hpp>
#include <solanatools/wallet/public_key.hpp>

int main() {
    using namespace solanatools;

    auto rpc = rpc::make_rpc_client(rpc::Cluster::Mainnet);
    wallet::PublicKey address("41zCUJsKk6cMB94DDtm99qWmyMZfp4GkAhhuz4xTwePu");

    const auto balance = rpc->get_balance(address);
    if (!balance.success) {
        std::cerr << "getBalance failed: " << balance.error->message << '\n';
        return 1;
    }

    std::cout << "balance: " << balance.value << " lamports\n";
    std::cout << "balance: " << std::fixed << std::setprecision(9)
              << core::Sol::from_lamports(balance.value) << " SOL\n";
    return 0;
}
```

## Wallets And Mnemonics

Generate an account directly:

```cpp
#include <iostream>

#include <solanatools/wallet/account.hpp>

int main() {
    using namespace solanatools;

    wallet::Account account = wallet::Account::generate();

    std::cout << "public key: " << account.public_key().to_base58() << '\n';
    std::cout << "secret key: " << account.secret_key_base58() << '\n';
    return 0;
}
```

Generate a mnemonic-backed wallet:

```cpp
#include <iostream>

#include <solanatools/wallet/wallet.hpp>

int main() {
    using namespace solanatools;

    wallet::Wallet wallet_handle(wallet::WordCount::Twelve);

    if (wallet_handle.mnemonic().has_value()) {
        std::cout << "mnemonic: " << wallet_handle.mnemonic()->sentence() << '\n';
    }

    std::cout << "derived account: "
              << wallet_handle.account().public_key().to_base58() << '\n';
    return 0;
}
```

Import an existing secret key:

```cpp
#include <solanatools/wallet/account.hpp>

int main() {
    using namespace solanatools;

    auto account = wallet::Account::from_secret_key_base58(
        "c1BzdtL4RByNQnzcaUq3WuNLuyY4tQogGT7JWwy4YGBE8FGSgWUH8eNJFyJgXNYtwTKq4emhC4V132QX9REwujm");

    return account.public_key().to_base58().empty() ? 1 : 0;
}
```

## Building And Sending A Transaction

The transaction builder composes instructions, compiles the message, signs it with the required accounts, and returns the wire bytes.

```cpp
#include <iostream>

#include <solanatools/programs/system_program.hpp>
#include <solanatools/rpc/client_factory.hpp>
#include <solanatools/transaction/transaction_builder.hpp>
#include <solanatools/wallet/account.hpp>

int main() {
    using namespace solanatools;

    auto rpc = rpc::make_rpc_client(rpc::Cluster::Devnet);
    wallet::Account from = wallet::Account::generate();
    wallet::Account to = wallet::Account::generate();

    const auto latest_blockhash = rpc->get_latest_blockhash();
    if (!latest_blockhash.success) {
        std::cerr << latest_blockhash.error->message << '\n';
        return 1;
    }

    transaction::TransactionBuilder builder;
    builder.set_fee_payer(from.public_key())
        .set_recent_blockhash(latest_blockhash.value)
        .add_instruction(programs::SystemProgram::transfer(
            from.public_key(),
            to.public_key(),
            5000));

    const auto wire_bytes = builder.build({from});
    const auto result = rpc->send_transaction(wire_bytes);
    if (!result.success) {
        std::cerr << result.error->message << '\n';
        return 1;
    }

    std::cout << "signature: " << result.value << '\n';
    return 0;
}
```

For offline or custom transport flows, you can keep the raw bytes returned by `builder.build(...)` and submit them later.

## API Areas

High-level namespaces exposed today:

- `solanatools::wallet`: accounts, keys, mnemonics, derived wallets
- `solanatools::transaction`: instructions, account metas, messages, transaction builder
- `solanatools::rpc`: RPC client, typed result models, request parameter helpers
- `solanatools::programs`: instruction builders for system and several Solana/SPL-related programs
- `solanatools::core`: utility types such as SOL/lamport conversions and encoding helpers

## Project Layout

- `include/solanatools`: public headers
- `src`: implementation
- `examples/quickstart.cpp`: runnable balance example
- `tests/solanatools_tests.cpp`: regression and fixture-backed coverage
- `data/bip39_english.txt`: generated BIP39 source data

## Notes

- The library is currently built as a static target named `solanatools`.
- On Windows, CMake copies required runtime DLLs next to the example and test executables after build.
- RPC methods return typed `RpcResult<T>` values with `success`, `value`, and `error` fields.
- Some program families and decoders are intentionally incomplete; check the headers under `include/solanatools/programs` for the currently exposed surface.