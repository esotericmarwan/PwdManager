#ifndef MYPRNG_HPP
#define MYPRNG_HPP

#include <cstdint>

class MyPRNG {

private:
    uint64_t initialSeed;
    uint64_t state;

public:
    MyPRNG();
    MyPRNG(uint64_t seed);

    uint64_t next();
    uint64_t next(uint64_t min, uint64_t max);

    uint64_t getSeed() const;
    void reset();
};

#endif