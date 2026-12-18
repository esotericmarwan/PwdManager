#ifndef PASSWORDGENERATOR_HPP
#define PASSWORDGENERATOR_HPP

#include <string>
#include <cstddef>
#include "random/MyCSPRNG.hpp"

struct PasswordConfig {
    size_t length = 12;

    bool lowercase = true;
    bool uppercase = true;
    bool digits = true;
    bool special = true;
};

class PasswordGenerator {

private:
    MyCSPRNG rng;

    std::string lowercase;
    std::string uppercase;
    std::string digits;
    std::string special;

    static constexpr size_t MIN_LENGTH = 8;

public:
    PasswordGenerator();

    std::string generate(const PasswordConfig& config);
};

#endif
