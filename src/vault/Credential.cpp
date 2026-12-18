#include "vault/Credential.hpp"

Credential::Credential(
    uint64_t id,
    const std::string& service,
    const std::string& username,
    const std::string& password
) :
    id(id),
    service(service),
    username(username),
    password(password) {}

uint64_t Credential::getId() const {
    return id;
}

const std::string& Credential::getService() const {
    return service;
}

const std::string& Credential::getUsername() const {
    return username;
}

const std::string& Credential::getPassword() const {
    return password;
}