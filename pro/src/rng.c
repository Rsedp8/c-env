#include "rng.h"

static uint64_t splitmix64(uint64_t *state) {
    uint64_t result = (*state += 0x9E3779B97F4A7C15ULL);
    result = (result ^ (result >> 30)) * 0xBF58476D1CE4E5B9ULL;
    result = (result ^ (result >> 27)) * 0x94D049BB133111EBULL;
    return result ^ (result >> 31);
}

void rng_seed(RNG *rng, uint64_t seed) {
    if (seed == 0) {
        seed = 0xDEADBEEFCAFEBABEULL;
    }
    uint64_t sm = seed;
    rng->state[0] = splitmix64(&sm);
    rng->state[1] = splitmix64(&sm);
}

uint64_t rng_next(RNG *rng) {
    uint64_t s1 = rng->state[0];
    const uint64_t s0 = rng->state[1];
    rng->state[0] = s0;
    s1 ^= s1 << 23;
    s1 ^= s1 >> 17;
    s1 ^= s0;
    s1 ^= s0 >> 26;
    rng->state[1] = s1;
    return rng->state[0] + rng->state[1];
}

int rng_range(RNG *rng, int max_value) {
    return (int)(rng_next(rng) % (uint64_t)max_value);
}

double rng_unit(RNG *rng) {
    return (rng_next(rng) >> 11) * (1.0 / 9007199254740992.0);
}
