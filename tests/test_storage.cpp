#include "storage/Storage.hpp"
#include "TestUtil.hpp"

#include <filesystem>
#include <fstream>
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

    // --- Successful save leaves no temp file behind ---
    {
        TempFile file("pwdmanager_test_storage_notmp.dat");
        const std::filesystem::path tmp = file.str() + ".tmp";

        Storage::save(file.str(), makeVaultData("pw", "data"));

        CHECK(std::filesystem::exists(file.path));
        CHECK(!std::filesystem::exists(tmp));
    }

    // --- Vault file is readable and writable by the owner only (0600) ---
    {
        TempFile file("pwdmanager_test_storage_perms.dat");

        Storage::save(file.str(), makeVaultData("pw", "data"));

        namespace fs = std::filesystem;
        const fs::perms expected =
            fs::perms::owner_read | fs::perms::owner_write;

        CHECK(fs::status(file.path).permissions() == expected);

        // Saving again must keep the restrictive permissions
        Storage::save(file.str(), makeVaultData("pw", "data2"));
        CHECK(fs::status(file.path).permissions() == expected);
    }

    // --- A stale temp file from an earlier crash does not break saving ---
    {
        TempFile file("pwdmanager_test_storage_stale.dat");
        const std::string tmp = file.str() + ".tmp";

        {
            std::ofstream stale(tmp, std::ios::binary);
            stale << "garbage left over from a crashed save";
        }

        VaultData original = makeVaultData("pw", "fresh data");
        Storage::save(file.str(), original);

        VaultData loaded = Storage::load(file.str());
        Encryption decryption("pw", loaded.salt);
        CHECK(decryption.decrypt(loaded.encrypted) == "fresh data");
        CHECK(!std::filesystem::exists(tmp));
    }

    // --- A failed save leaves the existing vault untouched ---
    {
        TempFile file("pwdmanager_test_storage_failsafe.dat");
        const std::filesystem::path tmp = file.str() + ".tmp";

        VaultData original = makeVaultData("pw", "precious data");
        Storage::save(file.str(), original);

        // A directory squatting on the temp path makes the save fail
        // before it can ever touch the real vault file.
        std::filesystem::create_directory(tmp);

        CHECK_THROWS(Storage::save(file.str(), makeVaultData("pw", "new")),
                     std::runtime_error);

        std::filesystem::remove(tmp);

        VaultData loaded = Storage::load(file.str());
        CHECK(loaded.salt == original.salt);
        CHECK(loaded.encrypted.ciphertext == original.encrypted.ciphertext);

        Encryption decryption("pw", loaded.salt);
        CHECK(decryption.decrypt(loaded.encrypted) == "precious data");
    }

    // --- Saving into a directory that does not exist throws ---
    {
        const std::string bad =
            (std::filesystem::temp_directory_path() /
             "pwdmanager_no_such_dir" / "vault.dat").string();

        CHECK_THROWS(Storage::save(bad, makeVaultData("pw", "x")),
                     std::runtime_error);
    }

    return finish("StorageTest");
}
