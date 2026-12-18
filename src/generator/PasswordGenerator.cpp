#include "generator/PasswordGenerator.hpp"
#include <stdexcept>

PasswordGenerator::PasswordGenerator() {
    lowercase = "abcdefghijklmnopqrstuvwxyz";
    uppercase = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    digits = "0123456789";
    special = "@#$%&!?";
}

std::string PasswordGenerator::generate(const PasswordConfig& config) {

    // Validate password length
    if (config.length < MIN_LENGTH)
        throw std::invalid_argument(
            "Password must be at least 8 characters"
        );

    // Validate enabled categories
    int enabledCategories = 0;

    if (config.lowercase) enabledCategories++;
    if (config.uppercase) enabledCategories++;
    if (config.digits) enabledCategories++;
    if (config.special) enabledCategories++;

    if (enabledCategories < 3)
        throw std::invalid_argument(
            "At least 3 character categories must be enabled"
        );

    // Build the character pool
    std::string pool;

    if (config.lowercase) pool += lowercase;
    if (config.uppercase) pool += uppercase;
    if (config.digits) pool += digits;
    if (config.special) pool += special;

    std::string password;

    bool valid = false;

    while (!valid) {

        password.clear();

        // Generate a candidate password
        for (size_t i = 0; i < config.length; i++) {

            uint64_t index = rng.next(
                0, static_cast<uint64_t>(pool.size() - 1)
            );

            password += pool[index];
        }

        // Check that every enabled category appears
        valid = true;

        if (config.lowercase &&
            password.find_first_of(lowercase) == std::string::npos)
            valid = false;

        if (config.uppercase &&
            password.find_first_of(uppercase) == std::string::npos)
            valid = false;

        if (config.digits &&
            password.find_first_of(digits) == std::string::npos)
            valid = false;

        if (config.special &&
            password.find_first_of(special) == std::string::npos)
            valid = false;
    }

    return password;
}
