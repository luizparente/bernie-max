/*
 * coins.h - The gold coins a broken present throws out.
 *
 * A present that breaks drops a random number of coins, 0 to
 * COIN_MAX_PER_PRESENT. They burst out of it like its debris, in a fan, up and
 * to the sides, and fall under the world's gravity onto whatever is solid:
 * the ground, a platform, a brick. They bounce a couple of times, lie there,
 * and after COIN_STAY_TIME seconds blink, faster and faster, and are gone. Bernie
 * takes one by touching it (once it has been out for COIN_PICKUP_DELAY).
 *
 * Randomness comes from a seeded generator inside the pool, so the simulation
 * stays deterministic and testable. No SDL here: fx.c and the renderer only read.
 */
#ifndef BERNIE_COINS_H
#define BERNIE_COINS_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "world/physics.h"
#include "core/rng.h"
#include "world/tilemap.h"
#include "core/tuning.h"

typedef struct Coin {
    bool active;
    bool taken;         /* picked up in the last tick: it is gone from the next one,
                         * so whoever looks after each tick sees it exactly once */
    Body body;          /* COIN_SIZE square */
    float age;          /* seconds since it came out of the present */
    int bounces;        /* times it has bounced off something below it */
    bool resting;       /* lying on something */
    float spin;         /* turns about its upright axis, so far (with a head start) */
    float spin_dir;     /* -1 or +1: which way it turns */
} Coin;

typedef struct CoinPool {
    Coin items[MAX_COINS];
    Rng rng;
} CoinPool;

/* Empties the pool and reseeds its generator. */
void coins_pool_clear(CoinPool *pool);

/*
 * Bursts a random number of coins (0 to COIN_MAX_PER_PRESENT) out of a present
 * whose middle is `centre`. Returns how many were made (fewer than drawn when
 * the pool is full).
 */
int coins_burst(CoinPool *pool, Vec2 centre);

/*
 * Where a burst may start: `centre` lowered, a pixel at a time, until a coin's box fits in the air there (never lower than `lowest_y`). A burst called for
 * over his head in a low gallery would otherwise start inside the ceiling (the user, 2026-12-18).
 */
Vec2 coins_free_centre(const TileMap *map, Vec2 centre, float lowest_y);

/* Advances every coin by one tick against `map`. A coin found inside solid ground is first pushed down out of it (COIN_UNSTICK_MAX_PX) or, if that is not enough, removed. */
void coins_pool_update(CoinPool *pool, const TileMap *map);

/*
 * Takes every coin that `body` touches (and that can be taken yet), marking
 * it `taken`. Returns how many.
 */
int coins_collect(CoinPool *pool, Rect body);

/* True from COIN_STAY_TIME on: it is blinking and about to go. */
bool coin_is_blinking(const Coin *coin);

/* Drawn this tick? Always, until it blinks; then on and off, ever quicker. */
bool coin_is_shown(const Coin *coin);

/* Where it is in the spin, 0..1 of a turn (0 shows its face). */
float coin_turn(const Coin *coin);

int coins_pool_active_count(const CoinPool *pool);

#endif /* BERNIE_COINS_H */
