#include "App.hpp"
#include "vault/Vault.hpp"
#include "security/Encryption.hpp"
#include "storage/Storage.hpp"
#include "generator/PasswordGenerator.hpp"

#include <iostream>
#include <string>
#include <filesystem>
#include <cstdint>
#include <memory>

static const std::string VAULT_FILE = "vault.dat";

void App::run() {

    Vault vault;
    std::string masterPassword;
    std::unique_ptr<Encryption> encryption;

    try {

        if (std::filesystem::exists(VAULT_FILE)) {

            std::cout << "Master password: ";
            std::getline(std::cin, masterPassword);

            VaultData data = Storage::load(VAULT_FILE);

            encryption = std::make_unique<Encryption>(
                masterPassword,
                data.salt
            );

            std::string plaintext =
                encryption->decrypt(data.encrypted);

            vault.deserialize(plaintext);

            std::cout << "Vault unlocked successfully!\n";
        }
        else {

            std::cout << "Create master password: ";
            std::getline(std::cin, masterPassword);

            if (masterPassword.empty()) {
                std::cout << "Password cannot be empty.\n";
                return;
            }

            auto salt = Encryption::generateSalt();

            encryption = std::make_unique<Encryption>(
                masterPassword,
                salt
            );

            VaultData data;
            data.salt = salt;
            data.encrypted = encryption->encrypt(vault.serialize());

            Storage::save(VAULT_FILE, data);

            std::cout << "Vault created successfully!\n";
        }

        auto saveVault = [&]() {

            VaultData data;

            data.salt = Storage::load(VAULT_FILE).salt;
            data.encrypted = encryption->encrypt(vault.serialize());

            Storage::save(VAULT_FILE, data);
        };

        PasswordGenerator generator;

        while (true) {

            std::cout << "\n===== PASSWORD MANAGER =====\n";
            std::cout << "1. Add credential\n";
            std::cout << "2. View credentials\n";
            std::cout << "3. Remove credential\n";
            std::cout << "4. Generate password\n";
            std::cout << "5. Save and exit\n";
            std::cout << "Choice: ";

            std::string choice;
            std::getline(std::cin, choice);

            if (choice == "1") {

                std::string service, username, password;

                std::cout << "Service: ";
                std::getline(std::cin, service);

                std::cout << "Username: ";
                std::getline(std::cin, username);

                std::cout << "Password: ";
                std::getline(std::cin, password);

                vault.addCredential(service, username, password);
                saveVault();

                std::cout << "Credential added!\n";
            }

            else if (choice == "2") {

                for (const auto& credential : vault.getCredentials()) {

                    std::cout << "\nID: " << credential.getId() << '\n';
                    std::cout << "Service: " << credential.getService() << '\n';
                    std::cout << "Username: " << credential.getUsername() << '\n';
                    std::cout << "Password: " << credential.getPassword() << '\n';
                }

                if (vault.getCredentials().empty())
                    std::cout << "Vault is empty.\n";
            }

            else if (choice == "3") {

                uint64_t id;

                std::cout << "Credential ID: ";

                std::string input;
                std::getline(std::cin, input);

                try {
                    id = std::stoull(input);
                }
                catch (...) {
                    std::cout << "Invalid ID.\n";
                    continue;
                }

                if (vault.removeCredential(id)) {
                    saveVault();
                    std::cout << "Credential removed!\n";
                }
                else {
                    std::cout << "Credential not found.\n";
                }
            }

            else if (choice == "4") {

                PasswordConfig config;

                std::cout << "Password length (minimum 8): ";

                std::string input;
                std::getline(std::cin, input);

                try {
                    config.length = std::stoul(input);
                }
                catch (...) {
                    std::cout << "Invalid length.\n";
                    continue;
                }

                try {
                    std::string password = generator.generate(config);
                    std::cout << "Generated password: " << password << '\n';
                }
                catch (const std::exception& e) {
                    std::cout << e.what() << '\n';
                }
            }

            else if (choice == "5") {

                saveVault();
                std::cout << "Vault saved. Goodbye!\n";
                break;
            }

            else {
                std::cout << "Invalid choice.\n";
            }
        }

    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
    }
}