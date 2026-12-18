#include "vault/Vault.hpp"
#include <algorithm>
#include <sstream>

void Vault::addCredential(
    const std::string& service,
    const std::string& username,
    const std::string& password
) {
    credentials.emplace_back(
        nextId++,
        service,
        username,
        password
    );
}

bool Vault::removeCredential(uint64_t id) {

    auto it = std::find_if(
        credentials.begin(),
        credentials.end(),
        [id](const Credential& credential) {
            return credential.getId() == id;
        }
    );

    if (it == credentials.end())
        return false;

    credentials.erase(it);
    return true;
}

Credential* Vault::findCredential(uint64_t id) {

    for (auto& credential : credentials) {
        if (credential.getId() == id)
            return &credential;
    }

    return nullptr;
}

const std::vector<Credential>& Vault::getCredentials() const {
    return credentials;
}
std::string Vault::serialize() const {

    std::ostringstream out;

    out << credentials.size() << '\n';

    for (const auto& credential : credentials) {
        out << credential.getId() << '\n';
        out << credential.getService() << '\n';
        out << credential.getUsername() << '\n';
        out << credential.getPassword() << '\n';
    }

    return out.str();
}

void Vault::deserialize(const std::string& data) {

    std::istringstream in(data);

    size_t count;
    in >> count;
    in.ignore();

    credentials.clear();
    nextId = 1;

    for (size_t i = 0; i < count; i++) {

        uint64_t id;
        std::string service, username, password;

        in >> id;
        in.ignore();

        std::getline(in, service);
        std::getline(in, username);
        std::getline(in, password);

        credentials.emplace_back(id, service, username, password);

        if (id >= nextId)
            nextId = id + 1;
    }
}