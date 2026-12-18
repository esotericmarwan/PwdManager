#include "vault/Vault.hpp"
#include "security/Encryption.hpp"
#include "storage/Storage.hpp"
#include "TestUtil.hpp"

#include <stdexcept>
#include <string>

// Mirrors what App does: vault -> encrypt -> disk -> decrypt -> vault.
static void saveVault(const std::string& path,
                      const Vault& vault,
                      const std::string& password) {
    VaultData data;
    data.salt = Encryption::generateSalt();

    Encryption encryption(password, data.salt);
    data.encrypted = encryption.encrypt(vault.serialize());

    Storage::save(path, data);
}

static Vault loadVault(const std::string& path, const std::string& password) {
    VaultData data = Storage::load(path);

    Encryption encryption(password, data.salt);
    std::string plaintext = encryption.decrypt(data.encrypted);

    Vault vault;
    vault.deserialize(plaintext);
    return vault;
}

int main() {

    const std::string password = "correct horse battery staple";

    // --- Full round trip with the right password ---
    {
        TempFile file("pwdmanager_test_integration.dat");

        Vault vault;
        vault.addCredential("GitHub", "marwan", "secret123");
        vault.addCredential("Google", "marwan@gmail.com", "password456");

        saveVault(file.str(), vault, password);

        Vault restored = loadVault(file.str(), password);

        CHECK(restored.getCredentials().size() == 2);

        Credential* github = restored.findCredential(1);
        CHECK(github != nullptr);
        if (github) {
            CHECK(github->getService() == "GitHub");
            CHECK(github->getPassword() == "secret123");
        }
    }

    // --- Wrong master password cannot open the vault ---
    {
        TempFile file("pwdmanager_test_integration_wrongpw.dat");

        Vault vault;
        vault.addCredential("GitHub", "marwan", "secret123");
        saveVault(file.str(), vault, password);

        CHECK_THROWS(loadVault(file.str(), "wrong password"),
                     std::runtime_error);
    }

    // --- Empty vault survives a full round trip ---
    {
        TempFile file("pwdmanager_test_integration_empty.dat");

        Vault vault;
        saveVault(file.str(), vault, password);

        Vault restored = loadVault(file.str(), password);
        CHECK(restored.getCredentials().empty());
    }

    // --- Modify, save again, reload ---
    {
        TempFile file("pwdmanager_test_integration_modify.dat");

        Vault vault;
        vault.addCredential("A", "a", "1");
        vault.addCredential("B", "b", "2");
        saveVault(file.str(), vault, password);

        Vault reopened = loadVault(file.str(), password);
        reopened.removeCredential(1);
        reopened.addCredential("C", "c", "3");
        saveVault(file.str(), reopened, password);

        Vault final_ = loadVault(file.str(), password);

        CHECK(final_.getCredentials().size() == 2);
        CHECK(final_.findCredential(1) == nullptr);
        CHECK(final_.findCredential(2) != nullptr);
        CHECK(final_.findCredential(3) != nullptr);
    }

    // --- The vault file does not contain plaintext secrets ---
    {
        TempFile file("pwdmanager_test_integration_plaintext.dat");

        Vault vault;
        vault.addCredential("VerySpecificServiceName", "uniqueUsername42",
                            "uniquePassword!99");
        saveVault(file.str(), vault, password);

        VaultData raw = Storage::load(file.str());
        std::string blob(raw.encrypted.ciphertext.begin(),
                         raw.encrypted.ciphertext.end());

        CHECK(blob.find("VerySpecificServiceName") == std::string::npos);
        CHECK(blob.find("uniqueUsername42") == std::string::npos);
        CHECK(blob.find("uniquePassword!99") == std::string::npos);
    }

    return finish("IntegrationTest");
}
