
#include "security/Encryption.hpp"
#include <stdexcept>

std::array<unsigned char, crypto_pwhash_SALTBYTES>
Encryption::generateSalt() {

    std::array<unsigned char, crypto_pwhash_SALTBYTES> salt;

    if (sodium_init() < 0)
        throw std::runtime_error("libsodium initialization failed");

    randombytes_buf(salt.data(), salt.size());

    return salt;
}

Encryption::Encryption(
    const std::string& masterPassword,
    const std::array<unsigned char, crypto_pwhash_SALTBYTES>& salt
) {

    if (sodium_init() < 0)
        throw std::runtime_error("libsodium initialization failed");

    if (crypto_pwhash(
        key.data(),
        key.size(),
        masterPassword.data(),
        static_cast<unsigned long long>(masterPassword.size()),
        salt.data(),
        crypto_pwhash_OPSLIMIT_INTERACTIVE,
        crypto_pwhash_MEMLIMIT_INTERACTIVE,
        crypto_pwhash_ALG_ARGON2ID13
    ) != 0) {
        throw std::runtime_error("Key derivation failed");
    }
}

Encryption::~Encryption() {
    sodium_memzero(key.data(), key.size());
}

EncryptedData Encryption::encrypt(const std::string& plaintext) const {

    EncryptedData result;

    randombytes_buf(result.nonce.data(), result.nonce.size());

    result.ciphertext.resize(
        plaintext.size() +
        crypto_aead_xchacha20poly1305_ietf_ABYTES
    );

    unsigned long long ciphertextLength = 0;

    if (crypto_aead_xchacha20poly1305_ietf_encrypt(
        result.ciphertext.data(),
        &ciphertextLength,
        reinterpret_cast<const unsigned char*>(plaintext.data()),
        plaintext.size(),
        nullptr,
        0,
        nullptr,
        result.nonce.data(),
        key.data()
    ) != 0) {
        throw std::runtime_error("Encryption failed");
    }

    result.ciphertext.resize(ciphertextLength);

    return result;
}

std::string Encryption::decrypt(const EncryptedData& data) const {

    if (data.ciphertext.size() <
        crypto_aead_xchacha20poly1305_ietf_ABYTES)
        throw std::runtime_error("Invalid ciphertext");

    std::string plaintext(
        data.ciphertext.size() -
        crypto_aead_xchacha20poly1305_ietf_ABYTES,
        '\0'
    );

    unsigned long long plaintextLength = 0;

    if (crypto_aead_xchacha20poly1305_ietf_decrypt(
        reinterpret_cast<unsigned char*>(plaintext.data()),
        &plaintextLength,
        nullptr,
        data.ciphertext.data(),
        data.ciphertext.size(),
        nullptr,
        0,
        data.nonce.data(),
        key.data()
    ) != 0) {
        throw std::runtime_error("Decryption failed: authentication error");
    }

    plaintext.resize(plaintextLength);

    return plaintext;
}
