#include "security/Encryption.hpp"
#include <iostream>
#include <cassert>

int main() {

    std::string masterPassword = "test-master-password";

    auto salt = Encryption::generateSalt();

    Encryption encryption(masterPassword, salt);

    std::string original = "My test password 123!";

    EncryptedData encrypted = encryption.encrypt(original);

    std::string decrypted = encryption.decrypt(encrypted);

    assert(original == decrypted);

    std::cout << "Encryption/decryption test passed!\n";

    // Test authentication
    encrypted.ciphertext[0] ^= 1;

    try {
        encryption.decrypt(encrypted);
        std::cerr << "Tampering test failed!\n";
        return 1;
    }
    catch (const std::runtime_error&) {
        std::cout << "Tampering detection test passed!\n";
    }

    return 0;
}