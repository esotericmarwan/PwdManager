#include "storage/Storage.hpp"
#include <iostream>
#include <cassert>

int main() {

    VaultData original;

    original.salt = Encryption::generateSalt();

    Encryption encryption("test-password", original.salt);

    original.encrypted = encryption.encrypt("MySecret123!");

    Storage::save("test_vault.dat", original);

    VaultData loaded = Storage::load("test_vault.dat");

    assert(original.salt == loaded.salt);
    assert(original.encrypted.nonce == loaded.encrypted.nonce);
    assert(original.encrypted.ciphertext == loaded.encrypted.ciphertext);

    Encryption decryption("test-password", loaded.salt);

    assert(decryption.decrypt(loaded.encrypted) == "MySecret123!");

    std::cout << "Storage test passed!\n";

    return 0;
}