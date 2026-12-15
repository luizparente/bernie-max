/*
 * thin_ice.[ch] - The lake's thin ice: patches of floor that break THIN_ICE_BREAK_SECONDS after the first thing steps on them.
 *
 * The map holds the patches as columns of TILE_THIN_ICE (both floor rows); this field is found from the map once
 * (thin_ice_scan) and then keeps each patch's clock. Nothing touches a patch: its clock starts the moment something stands
 * on it (thin_ice_step, called by the rules for him and for the sealions), and then runs to the end whether or not whatever
 * woke it stays (so lingering is what costs him, and crossing at once does not). It shows a crack more every
 * THIN_ICE_BREAK_SECONDS / THIN_ICE_CRACK_STAGES, and at the end the tiles turn to nothing: a hole to the water that whatever
 * stood on it falls into. A sealion coming up from below breaks one at once (thin_ice_shatter).
 * `events` of the last tick (thin_ice_begin_tick clears them) are what the effects and sounds listen to. No SDL.
 */
#ifndef BERNIE_THIN_ICE_H
#define BERNIE_THIN_ICE_H

#include <stdbool.h>
#include <stdint.h>

#include "core/tuning.h"
#include "world/tilemap.h"

#define MAX_THIN_PATCHES 512     /* half the lake is cracking ice in patches 4 wide: a level has a couple of hundred */

enum {
    THIN_ICE_EVENT_STEP = 1,        /* something has just stepped on it: the clock starts */
    THIN_ICE_EVENT_CRACK = 2,       /* a new crack opens */
    THIN_ICE_EVENT_BREAK = 4,       /* it has just gone: a hole to the water */
    THIN_ICE_EVENT_SHATTER = 8      /* it was broken from below, at once (with BREAK) */
};

typedef struct ThinPatch {
    int col;                /* its first column */
    int cols;               /* how many columns wide */
    float clock;            /* seconds since it was stepped on; < 0: not yet */
    int origin_col;         /* the column that was stepped on first: the cracks spread out from there (-1 before) */
    int cracks;             /* cracks open so far, 0 .. THIN_ICE_CRACK_STAGES */
    bool broken;            /* the hole is open */
    uint8_t events;
    float seconds;          /* how long after the first step it breaks: THIN_ICE_BREAK_SECONDS, or CRUMBLE_SECONDS for Blizzard Pass's crumbling ledges (thin_ice_set_seconds) */
} ThinPatch;

typedef struct ThinIceField {
    ThinPatch items[MAX_THIN_PATCHES];
    int count;
} ThinIceField;

/* Finds every run of thin-ice columns in `map`: a column with thin ice in any row (the lake's go all the way down, a crumbling ledge is one row); a run ends where a column has none. Returns how many patches. */
int thin_ice_scan(ThinIceField *field, const TileMap *map);

/* Every patch breaks `seconds` after the first step on it (the pass's crumbling ledges: CRUMBLE_SECONDS). */
void thin_ice_set_seconds(ThinIceField *field, float seconds);

/* Something stands on column `col`: the patch over it starts its clock (if it has not, and is not broken). True when it was this that started it. */
bool thin_ice_step(ThinIceField *field, int col);

/* Breaks the patch over `col` at once, from below (a sealion): the hole opens now. True when there was an unbroken patch to break. */
bool thin_ice_shatter(ThinIceField *field, TileMap *map, int col);

/* Starts a tick: forgets last tick's events (the steps and shatters of this one are recorded as they happen). */
void thin_ice_begin_tick(ThinIceField *field);

/* Later in the tick: advances every started clock, opens a crack at each stage, and at the end empties the tiles of the patch. */
void thin_ice_update(ThinIceField *field, TileMap *map);

/* The patch over `col`, or -1. */
int thin_ice_at(const ThinIceField *field, int col);

/* How far along it is: 0 (whole) .. 1 (the moment it goes). */
float thin_ice_progress(const ThinPatch *patch);

#endif /* BERNIE_THIN_ICE_H */
