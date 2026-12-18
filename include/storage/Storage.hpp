#ifndef STORAGE_HPP
#define STORAGE_HPP

#include "security/Encryption.hpp"
#include <string>
#include <vector>
#include <array>

struct VaultData {
    std::array<unsigned char, crypto_pwhash_SALTBYTES> salt;
    EncryptedData encrypted;
};

class Storage {

public:
    static void save(
        const std::string& filename,
        const VaultData& data
    );

    static VaultData load(
        const std::string& filename
    );
};

#endif