#include "storage/Storage.hpp"
#include "TestUtil.hpp"

#include <filesystem>
#include <stdexcept>
#include <string>

static VaultData makeVaultData(const std::string& password,
                               const std::string& plaintext) {
    VaultData data;
    data.salt = Encryption::generateSalt();

    Encryption encryption(password, data.salt);
    data.encrypted = encryption.encrypt(plaintext);

    return data;
}

int main() {

    // --- Save / load round trip ---
    {
        TempFile file("pwdmanager_test_storage_roundtrip.dat");

        VaultData original = makeVaultData("test-password", "MySecret123!");
        Storage::save(file.str(), original);

        VaultData loaded = Storage::load(file.str());

        CHECK(original.salt == loaded.salt);
        CHECK(original.encrypted.nonce == loaded.encrypted.nonce);
        CHECK(original.encrypted.ciphertext == loaded.encrypted.ciphertext);

        Encryption decryption("test-password", loaded.salt);
        CHECK(decryption.decrypt(loaded.encrypted) == "MySecret123!");
    }

    // --- Saving again overwrites the previous contents ---
    {
        TempFile file("pwdmanager_test_storage_overwrite.dat");

        VaultData first = makeVaultData("pw", "first version, quite a bit longer");
        Storage::save(file.str(), first);

        VaultData second = makeVaultData("pw", "second");
        Storage::save(file.str(), second);

        VaultData loaded = Storage::load(file.str());

        CHECK(loaded.salt == second.salt);
        CHECK(loaded.encrypted.ciphertext == second.encrypted.ciphertext);

        Encryption decryption("pw", loaded.salt);
        CHECK(decryption.decrypt(loaded.encrypted) == "second");
    }

    // --- Empty plaintext round-trips through storage ---
    {
        TempFile file("pwdmanager_test_storage_empty.dat");

        VaultData original = makeVaultData("pw", "");
        Storage::save(file.str(), original);

        VaultData loaded = Storage::load(file.str());
        Encryption decryption("pw", loaded.salt);
        CHECK(decryption.decrypt(loaded.encrypted).empty());
    }

    // --- Loading a missing file throws ---
    {
        TempFile file("pwdmanager_test_storage_missing.dat");
        CHECK_THROWS(Storage::load(file.str()), std::runtime_error);
    }

    // --- Loading a truncated file throws ---
    {
        TempFile file("pwdmanager_test_storage_truncated.dat");

        Storage::save(file.str(), makeVaultData("pw", "some secret data"));

        const auto size = std::filesystem::file_size(file.path);
        std::filesystem::resize_file(file.path, size - 5);

        CHECK_THROWS(Storage::load(file.str()), std::runtime_error);
    }

    // --- Loading a file shorter than the header throws ---
    {
        TempFile file("pwdmanager_test_storage_tiny.dat");

        Storage::save(file.str(), makeVaultData("pw", "x"));
        std::filesystem::resize_file(file.path, 10);

        CHECK_THROWS(Storage::load(file.str()), std::runtime_error);
    }

    return finish("StorageTest");
}
