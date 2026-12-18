#include "security/Encryption.hpp"
#include "TestUtil.hpp"

#include <stdexcept>
#include <string>

int main() {

    const std::string masterPassword = "test-master-password";
    const auto salt = Encryption::generateSalt();

    Encryption encryption(masterPassword, salt);

    // --- Round trip ---
    {
        const std::string original = "My test password 123!";
        EncryptedData encrypted = encryption.encrypt(original);
        CHECK(encryption.decrypt(encrypted) == original);
    }

    // --- Empty plaintext round-trips ---
    {
        EncryptedData encrypted = encryption.encrypt("");
        CHECK(encryption.decrypt(encrypted).empty());
    }

    // --- Plaintext with newlines and binary-ish bytes round-trips ---
    {
        const std::string original("line1\nline2\0hidden\n", 19);
        EncryptedData encrypted = encryption.encrypt(original);
        CHECK(encryption.decrypt(encrypted) == original);
    }

    // --- Ciphertext does not contain the plaintext ---
    {
        const std::string original = "very-recognisable-plaintext";
        EncryptedData encrypted = encryption.encrypt(original);
        std::string asString(encrypted.ciphertext.begin(),
                             encrypted.ciphertext.end());
        CHECK(asString.find(original) == std::string::npos);
    }

    // --- Fresh nonce on every encryption ---
    {
        EncryptedData a = encryption.encrypt("same input");
        EncryptedData b = encryption.encrypt("same input");
        CHECK(a.nonce != b.nonce);
        CHECK(a.ciphertext != b.ciphertext);
    }

    // --- Tampered ciphertext is rejected ---
    {
        EncryptedData encrypted = encryption.encrypt("tamper me");
        encrypted.ciphertext[0] ^= 1;
        CHECK_THROWS(encryption.decrypt(encrypted), std::runtime_error);
    }

    // --- Tampered authentication tag is rejected ---
    {
        EncryptedData encrypted = encryption.encrypt("tamper me");
        encrypted.ciphertext.back() ^= 1;
        CHECK_THROWS(encryption.decrypt(encrypted), std::runtime_error);
    }

    // --- Tampered nonce is rejected ---
    {
        EncryptedData encrypted = encryption.encrypt("tamper me");
        encrypted.nonce[0] ^= 1;
        CHECK_THROWS(encryption.decrypt(encrypted), std::runtime_error);
    }

    // --- Truncated ciphertext is rejected ---
    {
        EncryptedData encrypted = encryption.encrypt("short");
        encrypted.ciphertext.resize(
            crypto_aead_xchacha20poly1305_ietf_ABYTES - 1);
        CHECK_THROWS(encryption.decrypt(encrypted), std::runtime_error);
    }

    // --- Wrong master password is rejected ---
    {
        EncryptedData encrypted = encryption.encrypt("secret");
        Encryption wrong("not-the-password", salt);
        CHECK_THROWS(wrong.decrypt(encrypted), std::runtime_error);
    }

    // --- Same password with a different salt is rejected ---
    {
        EncryptedData encrypted = encryption.encrypt("secret");
        Encryption otherSalt(masterPassword, Encryption::generateSalt());
        CHECK_THROWS(otherSalt.decrypt(encrypted), std::runtime_error);
    }

    // --- Same password and salt derive the same key ---
    {
        EncryptedData encrypted = encryption.encrypt("secret");
        Encryption again(masterPassword, salt);
        CHECK(again.decrypt(encrypted) == "secret");
    }

    // --- Salts are random ---
    CHECK(Encryption::generateSalt() != Encryption::generateSalt());

    return finish("EncryptionTest");
}
