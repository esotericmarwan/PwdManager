#include "generator/PasswordGenerator.hpp"
#include "TestUtil.hpp"

#include <stdexcept>
#include <string>
#include <vector>

static const std::string LOWER   = "abcdefghijklmnopqrstuvwxyz";
static const std::string UPPER   = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
static const std::string DIGITS  = "0123456789";
static const std::string SPECIAL = "@#$%&!?";

static bool hasAnyOf(const std::string& s, const std::string& set) {
    return s.find_first_of(set) != std::string::npos;
}

int main() {

    PasswordGenerator generator;

    // --- Every valid category combination (3 or 4 enabled) ---
    for (int mask = 0; mask < 16; ++mask) {

        PasswordConfig config;
        config.lowercase = mask & 1;
        config.uppercase = mask & 2;
        config.digits    = mask & 4;
        config.special   = mask & 8;

        const int enabled = config.lowercase + config.uppercase +
                            config.digits + config.special;

        std::string allowed;
        if (config.lowercase) allowed += LOWER;
        if (config.uppercase) allowed += UPPER;
        if (config.digits)    allowed += DIGITS;
        if (config.special)   allowed += SPECIAL;

        if (enabled < 3) {
            config.length = 12;
            CHECK_THROWS(generator.generate(config), std::invalid_argument);
            continue;
        }

        for (size_t length : {8u, 12u, 32u, 128u}) {
            config.length = length;

            for (int i = 0; i < 50; ++i) {
                std::string pw = generator.generate(config);

                CHECK(pw.size() == length);
                CHECK(pw.find_first_not_of(allowed) == std::string::npos);

                if (config.lowercase) CHECK(hasAnyOf(pw, LOWER));
                if (config.uppercase) CHECK(hasAnyOf(pw, UPPER));
                if (config.digits)    CHECK(hasAnyOf(pw, DIGITS));
                if (config.special)   CHECK(hasAnyOf(pw, SPECIAL));

                // Disabled categories must never appear
                if (!config.lowercase) CHECK(!hasAnyOf(pw, LOWER));
                if (!config.uppercase) CHECK(!hasAnyOf(pw, UPPER));
                if (!config.digits)    CHECK(!hasAnyOf(pw, DIGITS));
                if (!config.special)   CHECK(!hasAnyOf(pw, SPECIAL));
            }
        }
    }

    // --- Length validation ---
    {
        PasswordConfig config;

        config.length = 7;
        CHECK_THROWS(generator.generate(config), std::invalid_argument);

        config.length = 0;
        CHECK_THROWS(generator.generate(config), std::invalid_argument);

        config.length = 8;
        CHECK(generator.generate(config).size() == 8);
    }

    // --- Passwords are not repeated ---
    {
        PasswordConfig config;
        config.length = 32;

        CHECK(generator.generate(config) != generator.generate(config));
    }

    return finish("GeneratorTest");
}
