cmake_minimum_required(VERSION 3.16)

project(PasswordManager
    VERSION 1.0
    DESCRIPTION "A C++ password manager"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Must be in the top-level CMakeLists.txt so `ctest` can find the tests.
enable_testing()

find_package(PkgConfig REQUIRED)
pkg_check_modules(SODIUM REQUIRED IMPORTED_TARGET libsodium)

# ---------------------------------------------------------------------
# Main application
# ---------------------------------------------------------------------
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

target_link_libraries(PasswordManager PRIVATE PkgConfig::SODIUM)

# ---------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------
# add_pwd_test(<target> <sources...>)
# Builds a test executable and registers it with CTest.
function(add_pwd_test target)
    add_executable(${target} ${ARGN})

    target_include_directories(${target} PRIVATE
        ${PROJECT_SOURCE_DIR}/include
        ${PROJECT_SOURCE_DIR}/tests
    )

    target_compile_options(${target} PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )

    target_link_libraries(${target} PRIVATE PkgConfig::SODIUM)

    add_test(NAME ${target} COMMAND ${target})
endfunction()

add_pwd_test(EncryptionTest
    tests/test_encryption.cpp
    src/security/Encryption.cpp
)

add_pwd_test(StorageTest
    tests/test_storage.cpp
    src/storage/Storage.cpp
    src/security/Encryption.cpp
)

add_pwd_test(VaultTest
    tests/test_vault.cpp
    src/vault/Vault.cpp
    src/vault/Credential.cpp
)

add_pwd_test(GeneratorTest
    tests/test_generator.cpp
    src/generator/PasswordGenerator.cpp
    src/random/MyCSPRNG.cpp
)

add_pwd_test(IntegrationTest
    tests/test_integration.cpp
    src/vault/Vault.cpp
    src/vault/Credential.cpp
    src/security/Encryption.cpp
    src/storage/Storage.cpp
)
install(TARGETS PasswordManager RUNTIME DESTINATION bin)
