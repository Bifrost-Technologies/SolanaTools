cmake_minimum_required(VERSION 3.24)

project(SolanaTools VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/data/bip39_english.txt" SolanaTools_BIP39_ENGLISH_WORDS ENCODING UTF-8)
list(LENGTH SolanaTools_BIP39_ENGLISH_WORDS SolanaTools_BIP39_ENGLISH_WORD_COUNT)
if(NOT SolanaTools_BIP39_ENGLISH_WORD_COUNT EQUAL 2048)
  message(FATAL_ERROR "Expected 2048 BIP39 English words, found ${SolanaTools_BIP39_ENGLISH_WORD_COUNT}.")
endif()
list(JOIN SolanaTools_BIP39_ENGLISH_WORDS "\",\n    \"" SolanaTools_BIP39_ENGLISH_WORDS_LITERAL)
set(SolanaTools_BIP39_ENGLISH_WORDS_LITERAL "\"${SolanaTools_BIP39_ENGLISH_WORDS_LITERAL}\"")
configure_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/bip39_english_words.hpp.in
  ${CMAKE_CURRENT_BINARY_DIR}/generated/bip39_english_words.hpp
  @ONLY
)

FetchContent_Declare(
  nlohmann_json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG v3.11.3
)

FetchContent_Declare(
  cpr
  GIT_REPOSITORY https://github.com/libcpr/cpr.git
  GIT_TAG 1.11.2
)

find_package(Sodium CONFIG QUIET)

if(NOT Sodium_FOUND AND NOT TARGET sodium)
  FetchContent_Declare(
    libsodium
    GIT_REPOSITORY https://github.com/robinlinden/libsodium-cmake.git
    GIT_TAG master
  )
  FetchContent_MakeAvailable(libsodium)
endif()

FetchContent_MakeAvailable(nlohmann_json cpr)

set(SolanaTools_SOURCES
  src/account.cpp
  src/base58.cpp
  src/ed25519_bip32.cpp
  src/message.cpp
  src/mnemonic.cpp
  src/private_key.cpp
  src/public_key.cpp
  src/rpc_client.cpp
  src/wallet.cpp
)

add_library(solanatools STATIC ${SolanaTools_SOURCES})
add_library(solanatools::cpp ALIAS solanatools)

target_include_directories(solanatools
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_BINARY_DIR}/generated
)

target_link_libraries(solanatools
  PUBLIC
    nlohmann_json::nlohmann_json
    cpr::cpr
)

if(TARGET sodium)
  target_link_libraries(solanatools PUBLIC sodium)
elseif(TARGET unofficial-sodium::sodium)
  target_link_libraries(solanatools PUBLIC unofficial-sodium::sodium)
elseif(TARGET Sodium::Sodium)
  target_link_libraries(solanatools PUBLIC Sodium::Sodium)
else()
  message(FATAL_ERROR "No libsodium target was found. Install Sodium or let FetchContent provide it.")
endif()

target_compile_features(solanatools PUBLIC cxx_std_20)

option(SolanaTools_BUILD_EXAMPLES "Build SolanaTools examples" ON)
option(SolanaTools_BUILD_TESTS "Build SolanaTools tests" ON)

function(SolanaTools_copy_runtime_dlls target_name)
  if(WIN32)
    add_custom_command(TARGET ${target_name} POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_RUNTIME_DLLS:${target_name}>
        $<TARGET_FILE_DIR:${target_name}>
      COMMAND_EXPAND_LISTS)
  endif()
endfunction()

if(SolanaTools_BUILD_EXAMPLES)
  add_executable(solanatools_quickstart examples/quickstart.cpp)
  target_link_libraries(solanatools_quickstart PRIVATE solanatools)
  SolanaTools_copy_runtime_dlls(solanatools_quickstart)
endif()

if(SolanaTools_BUILD_TESTS)
  enable_testing()
  add_executable(solanatools_tests tests/solanatools_tests.cpp)
  target_link_libraries(solanatools_tests PRIVATE solanatools)
  SolanaTools_copy_runtime_dlls(solanatools_tests)
  add_test(NAME solanatools_tests COMMAND solanatools_tests)
endif()