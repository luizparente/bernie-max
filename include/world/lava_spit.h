/*
 * lava_spit.h - The fire the lakes of the cave throw up.
 *
 * A spit is a blob of lava that leaves the surface of a lake going up, slows, turns and falls back into it
 * (LAVA_SPIT_*). The field only moves them; deciding where one is launched (a lake on screen) is the rule in
 * game_lava_spits.h, so this file knows nothing of the map. Touching one hurts him like any enemy. No SDL.
 */
#ifndef BERNIE_LAVA_SPIT_H
#define BERNIE_LAVA_SPIT_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/rng.h"
#include "core/tuning.h"

typedef struct LavaSpit {
    bool active;
    Vec2 pos;               /* top-left of its box */
    Vec2 vel;               /* px/s */
    float age;              /* seconds since it left the lava */
} LavaSpit;

typedef struct LavaSpitField {
    LavaSpit items[MAX_LAVA_SPITS];
    Rng rng;                /* its own stream: the level seed with LAVA_SPIT_SEED */
    int percent;            /* chance each tick (of 100) that a lake on screen throws one: LAVA_SPIT_PERCENT_PER_TICK, a test may zero it */
    int wait;               /* ticks until the next one may be thrown: LAVA_SPIT_MIN_GAP after every launch */
    int launches;           /* thrown so far: a rise is a launch (the sound and the sparks listen) */
    float last_x;           /* where the last one left the lava (its middle) */
} LavaSpitField;

/* Empties the field and starts its random stream from `seed`. */
void lava_spits_clear(LavaSpitField *field, uint32_t seed);

/* Throws one up from the surface at `x` (its middle); `speed_t` 0..1 picks its speed, `drift_t` -1..1 its sideways drift. False when full. */
bool lava_spits_launch(LavaSpitField *field, float x, float speed_t, float drift_t);

/* Moves every spit one tick; one that falls back to the surface is gone. */
void lava_spits_update(LavaSpitField *field);

Rect lava_spit_rect(const LavaSpit *spit);

/* The index of the first spit that overlaps `box`, or -1. */
int lava_spits_touching(const LavaSpitField *field, Rect box);

#endif /* BERNIE_LAVA_SPIT_H */
