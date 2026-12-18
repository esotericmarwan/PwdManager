
cmake_minimum_required(VERSION 3.16)

project(PasswordManager
    VERSION 1.0
    DESCRIPTION "A C++ password manager"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(PasswordManager
    src/main.cpp
    src/App.cpp
    src/random/MyPRNG.cpp
    src/random/MyCSPRNG.cpp
    src/generator/PasswordGenerator.cpp
    src/security/Encryption.cpp
    src/storage/Storage.cpp
    src/vault/Vault.cpp
    src/vault/Credential.cpp
)

target_include_directories(PasswordManager PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)

target_compile_options(PasswordManager PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(SODIUM REQUIRED IMPORTED_TARGET libsodium)

target_link_libraries(PasswordManager PRIVATE PkgConfig::SODIUM)

add_executable(EncryptionTest
    tests/test_encryption.cpp
    src/security/Encryption.cpp
)

target_include_directories(EncryptionTest PRIVATE include)
target_link_libraries(EncryptionTest PRIVATE PkgConfig::SODIUM)

add_executable(StorageTest
    tests/test_storage.cpp
    src/storage/Storage.cpp
    src/security/Encryption.cpp
)

target_include_directories(StorageTest PRIVATE include)
target_link_libraries(StorageTest PRIVATE PkgConfig::SODIUM)

add_executable(VaultTest
    tests/test_vault.cpp
    src/vault/Vault.cpp
    src/vault/Credential.cpp
)

target_include_directories(VaultTest PRIVATE include)
