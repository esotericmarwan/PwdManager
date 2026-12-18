#include "vault/Vault.hpp"
#include "TestUtil.hpp"

#include <string>

int main() {

    // --- Add and find ---
    {
        Vault vault;
        vault.addCredential("GitHub", "marwan", "secret123");
        vault.addCredential("Google", "marwan@gmail.com", "password456");

        CHECK(vault.getCredentials().size() == 2);

        Credential* github = vault.findCredential(1);
        CHECK(github != nullptr);
        if (github) {
            CHECK(github->getId() == 1);
            CHECK(github->getService() == "GitHub");
            CHECK(github->getUsername() == "marwan");
            CHECK(github->getPassword() == "secret123");
        }

        Credential* google = vault.findCredential(2);
        CHECK(google != nullptr);
        if (google)
            CHECK(google->getService() == "Google");

        CHECK(vault.findCredential(999) == nullptr);
    }

    // --- Serialize / deserialize round trip ---
    {
        Vault vault;
        vault.addCredential("GitHub", "marwan", "secret123");
        vault.addCredential("Google", "marwan@gmail.com", "password456");

        Vault restored;
        restored.deserialize(vault.serialize());

        CHECK(restored.getCredentials().size() == 2);

        Credential* first = restored.findCredential(1);
        Credential* second = restored.findCredential(2);

        CHECK(first != nullptr);
        CHECK(second != nullptr);

        if (first && second) {
            CHECK(first->getService() == "GitHub");
            CHECK(first->getUsername() == "marwan");
            CHECK(first->getPassword() == "secret123");
            CHECK(second->getService() == "Google");
            CHECK(second->getUsername() == "marwan@gmail.com");
            CHECK(second->getPassword() == "password456");
        }
    }

    // --- Empty vault round-trips ---
    {
        Vault vault;
        Vault restored;
        restored.addCredential("stale", "stale", "stale");
        restored.deserialize(vault.serialize());

        CHECK(restored.getCredentials().empty());
    }

    // --- Special characters and empty fields survive a round trip ---
    {
        Vault vault;
        vault.addCredential("Bank & Co.", "user name", "p@ss w0rd #$%&!?");
        vault.addCredential("NoUsername", "", "pw");

        Vault restored;
        restored.deserialize(vault.serialize());

        CHECK(restored.getCredentials().size() == 2);

        Credential* first = restored.findCredential(1);
        Credential* second = restored.findCredential(2);

        if (first) {
            CHECK(first->getService() == "Bank & Co.");
            CHECK(first->getUsername() == "user name");
            CHECK(first->getPassword() == "p@ss w0rd #$%&!?");
        } else {
            CHECK(first != nullptr);
        }

        if (second) {
            CHECK(second->getUsername().empty());
            CHECK(second->getPassword() == "pw");
        } else {
            CHECK(second != nullptr);
        }
    }

    // --- Removal ---
    {
        Vault vault;
        vault.addCredential("A", "a", "1");
        vault.addCredential("B", "b", "2");
        vault.addCredential("C", "c", "3");

        CHECK(vault.removeCredential(2) == true);
        CHECK(vault.getCredentials().size() == 2);
        CHECK(vault.findCredential(2) == nullptr);
        CHECK(vault.findCredential(1) != nullptr);
        CHECK(vault.findCredential(3) != nullptr);

        // Removing a missing id fails and changes nothing
        CHECK(vault.removeCredential(2) == false);
        CHECK(vault.removeCredential(999) == false);
        CHECK(vault.getCredentials().size() == 2);
    }

    // --- Ids are never reused after removal ---
    {
        Vault vault;
        vault.addCredential("A", "a", "1");
        vault.addCredential("B", "b", "2");
        vault.removeCredential(2);
        vault.addCredential("C", "c", "3");

        CHECK(vault.findCredential(2) == nullptr);
        CHECK(vault.findCredential(3) != nullptr);
    }

    // --- After deserialize, new ids continue past the highest stored id ---
    {
        Vault vault;
        vault.addCredential("A", "a", "1");
        vault.addCredential("B", "b", "2");
        vault.addCredential("C", "c", "3");
        vault.removeCredential(2);

        Vault restored;
        restored.deserialize(vault.serialize());
        restored.addCredential("D", "d", "4");

        CHECK(restored.getCredentials().size() == 3);
        CHECK(restored.findCredential(4) != nullptr);
        CHECK(restored.findCredential(2) == nullptr);
    }

    return finish("VaultTest");
}
