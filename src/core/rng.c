#include "core/rng.h"

/* Used in place of a zero state, which xorshift can never leave. */
#define RNG_FALLBACK_STATE 0x2545F491u

uint32_t rng_hash(uint32_t value)
{
    /* MurmurHash3's 32-bit finaliser. */
    value ^= value >> 16;
    value *= 0x85EBCA6Bu;
    value ^= value >> 13;
    value *= 0xC2B2AE35u;
    value ^= value >> 16;
    return value;
}

void rng_seed(Rng *rng, uint32_t seed)
{
    /* Offset first so that seed 0 does not hash to the forbidden state 0. */
    rng->state = rng_hash(seed + 0x9E3779B9u);
    if (rng->state == 0) {
        rng->state = RNG_FALLBACK_STATE;
    }
}

uint32_t rng_next(Rng *rng)
{
    uint32_t x = rng->state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng->state = x;
    return x;
}

int rng_range(Rng *rng, int low, int high)
{
    if (high <= low) {
        return low;
    }
    const uint32_t span = (uint32_t)high - (uint32_t)low + 1u;
    /* Multiply-shift keeps the high bits, which are the best ones. */
    const uint32_t offset = (uint32_t)(((uint64_t)rng_next(rng) * span) >> 32);
    return (int)((uint32_t)low + offset);
}

bool rng_percent(Rng *rng, int percent)
{
    return rng_range(rng, 0, 99) < percent;
}

float rng_float(Rng *rng, float low, float high)
{
    const float unit = (float)(rng_next(rng) >> 8) / 16777216.0f;
    return low + (high - low) * unit;
}
