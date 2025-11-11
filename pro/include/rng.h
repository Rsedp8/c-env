#ifndef RNG_H
#define RNG_H

#include <stdint.h>

typedef struct {
    uint64_t state[2];
} RNG;

void rng_seed(RNG *rng, uint64_t seed);
uint64_t rng_next(RNG *rng);
int rng_range(RNG *rng, int max_value);
double rng_unit(RNG *rng);

#endif
