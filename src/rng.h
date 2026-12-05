/*
 * rng.h - Small deterministic pseudo-random generator (xorshift32).
 *
 * Everything random in the game (level layout, particle jitter) draws from
 * one of these, seeded explicitly, so a given seed always replays the same way.
 * It is not suitable for anything security related.
 */
#ifndef BERNIE_RNG_H
#define BERNIE_RNG_H

#include <stdbool.h>
#include <stdint.h>

typedef struct Rng {
    uint32_t state;     /* never zero once seeded */
} Rng;

/* Scrambles `value` into a well-mixed 32-bit number (a hash, not a stream). */
uint32_t rng_hash(uint32_t value);

/* Seeds from any value, including 0; nearby seeds give unrelated streams. */
void rng_seed(Rng *rng, uint32_t seed);

/* Next raw 32-bit value. */
uint32_t rng_next(Rng *rng);

/* Uniform integer in [low, high], both included; `low` if high <= low. */
int rng_range(Rng *rng, int low, int high);

/* True with a probability of `percent` / 100 (0 never, 100 always). */
bool rng_percent(Rng *rng, int percent);

/* Uniform value in [low, high). */
float rng_float(Rng *rng, float low, float high);

#endif /* BERNIE_RNG_H */
