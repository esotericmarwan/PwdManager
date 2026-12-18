#ifndef MYCSPRNG_HPP
#define MYCSPRNG_HPP

#include <cstdint>

class MyCSPRNG {

public:
    MyCSPRNG();

    uint64_t next();
    uint64_t next(uint64_t min, uint64_t max);
};

#endif