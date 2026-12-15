/*
 * icicle.[ch] - The icicle clusters that hang under Blizzard Pass's overhangs.
 *
 * A cluster hangs ICICLE_LENGTH_PX under a rock (a brick with open air under it and at least ICICLE_MIN_ROWS_UP rows of it over the floor, so standing under one is safe and jumping
 * into one is not). ICICLE_DROP_PERCENT of them fall when he passes (rolled once, at spawn): when he is within ICICLE_TRIGGER_PX of one it shakes for ICICLE_SHAKE_TIME, then drops
 * and shatters where it lands. A hanging or falling cluster shoves him like a thorn. Placed from a stream of its own, ICICLE_GAP_MIN_COLS..MAX apart. No SDL.
 */
#ifndef BERNIE_ICICLE_H
#define BERNIE_ICICLE_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/tilemap.h"

typedef enum IcicleState {
    ICICLE_HANGING,
    ICICLE_SHAKING,
    ICICLE_FALLING,
    ICICLE_SHATTERED        /* gone: for a tick it reports the burst, then it is inactive */
} IcicleState;

enum {
    ICICLE_EVENT_SHAKE = 1,
    ICICLE_EVENT_FALL = 2,
    ICICLE_EVENT_SHATTER = 4
};

typedef struct Icicle {
    bool active;
    IcicleState state;
    float x;                /* its middle */
    float top;              /* the underside of the rock it hangs from */
    float fell;             /* px dropped so far */
    float vy;
    float timer;
    bool drops;             /* it will fall when he passes */
    int variant;
    uint8_t events;
} Icicle;

typedef struct IcicleField {
    Icicle items[MAX_ICICLES];
} IcicleField;

void icicles_clear(IcicleField *icicles);

/* Hangs one under the rock whose underside is at `top`, its middle at world x. False when full. */
bool icicles_add(IcicleField *icicles, float x, float top, bool drops, int variant);

/* Along columns `first_col`..`last_col`, from `seed`. Returns how many. */
int icicles_place(IcicleField *icicles, const TileMap *map, uint32_t seed, int first_col, int last_col);

/* One tick, with his x (world px). */
void icicles_update(IcicleField *icicles, const TileMap *map, float target_x);

/* The box of the cluster as it is now. */
Rect icicle_rect(const Icicle *icicle);

/* The cluster (hanging, shaking or falling) touching `body`, the first, or -1. */
int icicles_touching(const IcicleField *icicles, Rect body);

int icicles_count(const IcicleField *icicles);

#endif /* BERNIE_ICICLE_H */
