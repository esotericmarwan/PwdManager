#ifndef CREDENTIAL_HPP
#define CREDENTIAL_HPP

#include <string>
#include <cstdint>

class Credential {

private:
    uint64_t id;
    std::string service;
    std::string username;
    std::string password;

public:
    Credential(
        uint64_t id,
        const std::string& service,
        const std::string& username,
        const std::string& password
    );

    uint64_t getId() const;
    const std::string& getService() const;
    const std::string& getUsername() const;
    const std::string& getPassword() const;
};

#endif