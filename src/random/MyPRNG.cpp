#include "random/MyPRNG.hpp"
#include <chrono>
#include <stdexcept>

MyPRNG::MyPRNG() {

    initialSeed = std::chrono::steady_clock::now()
                      .time_since_epoch()
                      .count();

    if (initialSeed == 0)
        initialSeed = 1;

    state = initialSeed;
}

MyPRNG::MyPRNG(uint64_t seed) {

    initialSeed = (seed == 0) ? 1 : seed;

    state = initialSeed;
}

uint64_t MyPRNG::next() {

    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;

    return state;
}

uint64_t MyPRNG::next(uint64_t min, uint64_t max) {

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

uint64_t MyPRNG::getSeed() const {
    return initialSeed;
}

void MyPRNG::reset() {
    state = initialSeed;
}