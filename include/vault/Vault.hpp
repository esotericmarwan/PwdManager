#ifndef VAULT_HPP
#define VAULT_HPP

#include "vault/Credential.hpp"
#include <vector>
#include <cstdint>
#include <string>

class Vault {

private:
    std::vector<Credential> credentials;
    uint64_t nextId = 1;

public:
    void addCredential(
        const std::string& service,
        const std::string& username,
        const std::string& password
    );

    bool removeCredential(uint64_t id);

    Credential* findCredential(uint64_t id);

    const std::vector<Credential>& getCredentials() const;
    std::string serialize() const;
    void deserialize(const std::string& data);
};

#endif