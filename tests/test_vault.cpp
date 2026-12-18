#include "vault/Vault.hpp"
#include <cassert>
#include <iostream>

int main() {

    Vault vault;

    vault.addCredential("GitHub", "marwan", "secret123");
    vault.addCredential("Google", "marwan@gmail.com", "password456");

    std::string serialized = vault.serialize();

    Vault restored;
    restored.deserialize(serialized);

    assert(restored.getCredentials().size() == 2);

    assert(restored.findCredential(1)->getService() == "GitHub");
    assert(restored.findCredential(2)->getService() == "Google");

    std::cout << "Vault serialization test passed!\n";

    return 0;
}