#ifndef ENCRYPTION_HPP
#define ENCRYPTION_HPP

#include <sodium.h>
#include <string>
#include <vector>
#include <array>

struct EncryptedData {
    std::array<unsigned char, crypto_aead_xchacha20poly1305_ietf_NPUBBYTES> nonce;
    std::vector<unsigned char> ciphertext;
};

class Encryption {

private:
    std::array<unsigned char, crypto_aead_xchacha20poly1305_ietf_KEYBYTES> key;

public:
    static std::array<unsigned char, crypto_pwhash_SALTBYTES> generateSalt();

    Encryption(
        const std::string& masterPassword,
        const std::array<unsigned char, crypto_pwhash_SALTBYTES>& salt
    );

    ~Encryption();

    Encryption(const Encryption&) = delete;
    Encryption& operator=(const Encryption&) = delete;

    EncryptedData encrypt(const std::string& plaintext) const;

    std::string decrypt(const EncryptedData& data) const;
};

#endif