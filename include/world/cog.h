/*
 * cog.[ch] - The Elf Workshop's wall gear teeth: a brass gear bolted to the face of a wall (a step up in the floor two tiles or more tall), turning, its six teeth
 *   sweeping the foot of the wall where he would take off for the climb. Only the teeth hurt (a small box each: the gaps between them are windows he can pass through),
 *   and touching one shoves him back like a penguin does; the gear's disc is not solid. It is half out of the wall, half in it. No SDL.
 */
#ifndef BERNIE_COG_H
#define BERNIE_COG_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/tilemap.h"

enum {
    COG_EVENT_TOOTH = 1         /* a tooth has just swung past the floor: the painter's spark and the click */
};

typedef struct Cog {
    bool active;
    Vec2 centre;        /* on the face of a wall that stands to its right */
    float angle;        /* radians turned (the painter) */
    uint8_t events;
} Cog;

typedef struct CogField {
    Cog items[MAX_COGS];
} CogField;

void cogs_clear(CogField *cogs);

/* Bolts one on at `centre`, on a wall to its right. False when full. */
bool cogs_add(CogField *cogs, Vec2 centre);

/*
 * Cogs on the face of the walls in columns `first_col`..`last_col`: a step up of COG_STEP_MIN_ROWS or more (to its right: it faces left), with COG_FLAT_BEFORE_COLS of
 * level floor before it and open air over that, `percent` of them; from `seed` (a stream of its own). Returns how many.
 */
int cogs_place(CogField *cogs, const TileMap *map, uint32_t seed, int first_col, int last_col, int percent);

void cogs_update(CogField *cogs);

/* The box of tooth `k` (0 .. COG_TEETH - 1) of `cog` now. */
Rect cog_tooth_rect(const Cog *cog, int k);

/* The cog whose tooth (on the open side of the wall) touches `body`, or -1. */
int cogs_touching(const CogField *cogs, Rect body);

int cogs_count(const CogField *cogs);

#endif /* BERNIE_COG_H */
