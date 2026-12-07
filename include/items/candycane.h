/*
 * candycane.h - Candy canes planted in the snow.
 *
 * They are scenery Bernie can use rather than obstacles: they never block him
 * (he walks behind them) and have no collision. Standing in front of one lets
 * him take it, see player.h. The level generator scatters them over flat,
 * open, snowy ground every now and then; where they go depends only on the
 * level's seed, so a level always has the same ones.
 */
#ifndef BERNIE_CANDYCANE_H
#define BERNIE_CANDYCANE_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "world/tilemap.h"
#include "core/tuning.h"

typedef struct Cane {
    bool active;        /* false once taken */
    Vec2 base;          /* where it meets the snow: x is its middle */
    bool hook_left;     /* which way the crook turns (looks only) */
    float tilt;         /* degrees it leans from upright, + toward +x (looks only) */
    int hits_left;      /* a cane put back by hand keeps the wear it had as a sword:
                         * the hits it has left; 0 for a fresh one (all of them) */
} Cane;

typedef struct CaneField {
    Cane items[MAX_CANES];
} CaneField;

void canes_clear(CaneField *canes);

/*
 * Plants canes in `map` between columns `first_col` and `last_col`, from
 * `seed`. A cane needs flat snowy ground three tiles wide with open air three
 * tiles high above it (no blocks, bars or floating bricks), and canes are
 * CANE_GAP_MIN_COLS to CANE_GAP_MAX_COLS apart. Each leans a random angle, up
 * to CANE_MAX_TILT_DEGREES, to either side, so none stand dead straight.
 * Returns how many were planted.
 */
int canes_place(CaneField *canes, const TileMap *map, uint32_t seed,
                int first_col, int last_col);

/*
 * Whether `col` is a good place to stand something in the snow: flat snowy
 * ground three tiles wide with open air three tiles high above it (no blocks,
 * bars or floating bricks). Gives the surface row. The boomerang uses the same.
 */
bool cane_spot_is_good(const TileMap *map, int col, int *surface_row);

/* Plants one upright cane by hand (tests, the test room). False when full. */
bool canes_add(CaneField *canes, Vec2 base, bool hook_left);

/* The same, leaning `tilt` degrees (clamped to CANE_MAX_TILT_DEGREES). */
bool canes_add_tilted(CaneField *canes, Vec2 base, bool hook_left, float tilt);

/*
 * Sticks a cane back in the snow: leaning `tilt` degrees (clamped), carrying the
 * `hits_left` of a sword (0: a fresh one). It goes in the first free slot other
 * than `avoid` (a slot just emptied, so that whoever watches the slots sees
 * one cane taken and another planted, not one unchanged), or in `avoid` itself
 * if that is the only free one; pass -1 to avoid none. Returns the slot, or -1
 * when the field is full.
 */
int canes_plant(CaneField *canes, Vec2 base, bool hook_left, float tilt,
                int hits_left, int avoid);

/*
 * The box a cane takes up, for standing in front of it: straight up from where
 * it meets the snow, whatever its lean (a few pixels at most).
 */
Rect cane_rect(const Cane *cane);

/*
 * The cane whose box overlaps `body` (the closest in x if several), or -1.
 * Taken canes are ignored.
 */
int canes_touching(const CaneField *canes, Rect body);

/* Takes a cane out of the field (no-op for a bad index). */
void canes_take(CaneField *canes, int index);

int canes_count(const CaneField *canes);

#endif /* BERNIE_CANDYCANE_H */
