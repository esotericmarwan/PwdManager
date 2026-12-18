#include "storage/Storage.hpp"
#include <fstream>
#include <stdexcept>

void Storage::save(
    const std::string& filename,
    const VaultData& data
) {
    std::ofstream file(filename, std::ios::binary);

    if (!file)
        throw std::runtime_error("Failed to open vault file");

    file.write(
        reinterpret_cast<const char*>(data.salt.data()),
        data.salt.size()
    );

    file.write(
        reinterpret_cast<const char*>(data.encrypted.nonce.data()),
        data.encrypted.nonce.size()
    );

    uint64_t ciphertextSize = data.encrypted.ciphertext.size();

    file.write(
        reinterpret_cast<const char*>(&ciphertextSize),
        sizeof(ciphertextSize)
    );

    file.write(
        reinterpret_cast<const char*>(data.encrypted.ciphertext.data()),
        ciphertextSize
    );

    if (!file)
        throw std::runtime_error("Failed to write vault file");
}

VaultData Storage::load(const std::string& filename) {

    std::ifstream file(filename, std::ios::binary);

    if (!file)
        throw std::runtime_error("Failed to open vault file");

    VaultData data;

    file.read(
        reinterpret_cast<char*>(data.salt.data()),
        data.salt.size()
    );

    file.read(
        reinterpret_cast<char*>(data.encrypted.nonce.data()),
        data.encrypted.nonce.size()
    );

    uint64_t ciphertextSize = 0;

    file.read(
        reinterpret_cast<char*>(&ciphertextSize),
        sizeof(ciphertextSize)
    );

    data.encrypted.ciphertext.resize(ciphertextSize);

    file.read(
        reinterpret_cast<char*>(data.encrypted.ciphertext.data()),
        ciphertextSize
    );

    if (!file)
        throw std::runtime_error("Invalid or corrupted vault file");

    return data;
}