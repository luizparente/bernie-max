/*
 * mine_lamp.[ch] - The lamps of Abandoned Mine: the rare wall lanterns and hanging lamps that make small pools of light in the dark.
 *
 * A pool shows the area round it (the darkness is cut away there: render/draw_mine_darkness.c reads `mine_lights`) and its lamp glows amber, the only warm colour of the stage. They stand
 * MINE_LAMP_GAP_MIN_COLS..MAX apart along the level, from a stream of their own, and a few are put by hand where it matters (the cart's boarding flat, the torch's bay, the ends of the gallery,
 * the shaft's landings, the surface): they mark safe or important spots. A lamp flickers (`mine_lamp_flicker`, 0.85..1: its radius and its glow). No SDL.
 */
#ifndef BERNIE_MINE_LAMP_H
#define BERNIE_MINE_LAMP_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/tilemap.h"

typedef struct MineLamp {
    bool active;
    Vec2 pos;               /* the flame's middle, in world px */
    float chain;            /* how far the chain runs up from the flame to the roof, px */
    float phase;            /* seconds into its flicker (rolled once, at spawn) */
} MineLamp;

typedef struct MineLampField {
    MineLamp items[MAX_MINE_LAMPS];
} MineLampField;

void mine_lamps_clear(MineLampField *lamps);

/* Where a lamp's flame hangs over the floor whose top is on row `floor_row`: MINE_LAMP_HANG_PX above it, never closer than MINE_LAMP_MIN_DROP_PX to the roof. */
float mine_lamp_flame_y(int floor_row);

/* Hangs one on column `col` over the floor on row `floor_row`: its chain runs up to the roof. False when full. */
bool mine_lamps_add(MineLampField *lamps, int col, int floor_row, float phase);

/* Along columns `first_col`..`last_col` of flat floor, MINE_LAMP_GAP_MIN_COLS..MAX apart; from `seed` (a stream of its own). Returns how many. */
int mine_lamps_place(MineLampField *lamps, const TileMap *map, uint32_t seed, int first_col, int last_col);

int mine_lamps_count(const MineLampField *lamps);

/* How steady a lamp burns now, 0.85..1, for `lamp` at `time` seconds. */
float mine_lamp_flicker(const MineLamp *lamp, float time);

#endif /* BERNIE_MINE_LAMP_H */
