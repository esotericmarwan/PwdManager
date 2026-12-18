#include "random/MyCSPRNG.hpp"
#include <sys/random.h>
#include <stdexcept>
#include <cerrno>

MyCSPRNG::MyCSPRNG() {}

uint64_t MyCSPRNG::next() {

    uint64_t value;

    size_t remaining = sizeof(value);

    unsigned char* ptr =
        reinterpret_cast<unsigned char*>(&value);

    while (remaining > 0) {

        ssize_t result = getrandom(ptr, remaining, 0);

        if (result < 0) {
            if (errno == EINTR)
                continue;

            throw std::runtime_error("getrandom failed");
        }

        if (result == 0)
            throw std::runtime_error("getrandom returned zero bytes");

        ptr += result;
        remaining -= static_cast<size_t>(result);
    }

    return value;
}

uint64_t MyCSPRNG::next(uint64_t min, uint64_t max) {

    if (min > max)
        throw std::invalid_argument("Invalid range");

    uint64_t range = max - min + 1;

    if (range == 0)
        return next();

    uint64_t threshold = -range % range;

    uint64_t x;

    do {
        x = next();
    } while (x < threshold);

    return min + (x % range);
}