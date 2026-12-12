/*
 * belt.[ch] - The Elf Workshop's conveyor belts.
 *
 * A belt is a run of TILE_BELT floor (solid, like ground) that carries whatever stands on it: Bernie, the tin soldiers, the rolling toys. It runs one way at one of three
 * paces (BELT_SPEED_*); a SWITCHING belt shudders to a stop for BELT_SWITCH_WARN seconds and then runs the other way, every BELT_SWITCH_PERIOD seconds. The speeds are
 * under what he runs at, so a belt slows him but never stops him. The map holds the tiles; this field holds their direction, pace and clock. No SDL.
 */
#ifndef BERNIE_BELT_H
#define BERNIE_BELT_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef struct Belt {
    bool active;
    int first_col;
    int last_col;
    int dir;                /* -1 or +1: the way it runs to begin with */
    float speed;            /* px/s */
    bool switching;         /* it reverses now and again */
    float timer;            /* seconds on the clock of a switching belt */
    int flips;              /* times it has reversed */
    uint8_t events;
} Belt;

enum {
    BELT_EVENT_FLIP = 1,    /* it has just reversed */
    BELT_EVENT_HALT = 2     /* it has just begun to shudder to a stop */
};

typedef struct BeltField {
    Belt items[MAX_BELTS];
} BeltField;

void belts_clear(BeltField *belts);

/* Lays a belt on columns `first_col`..`last_col` of the surface at `row` (the floor tile there becomes TILE_BELT). False when the field is full or the run is empty. */
bool belts_lay(BeltField *belts, TileMap *map, int row, int first_col, int last_col, int dir, float speed, bool switching);

/*
 * Belts on the flat runs between `first_col` and `last_col` (a run: one surface row, open air over it, at least BELT_MIN_COLS long), each run with
 * `percent` in a hundred, one way or the other, at a pace of its own, BELT_SWITCH_PERCENT of them switching; from `seed` (a stream of its own). Returns how many.
 */
int belts_place(BeltField *belts, TileMap *map, uint32_t seed, int first_col, int last_col, int percent);

int belts_count(const BeltField *belts);

/* One tick. */
void belts_update(BeltField *belts);

/* The belt whose tiles include `col`, or -1. */
int belts_at(const BeltField *belts, int col);

/* The way it runs now (-1 or +1) and how fast (px/s, signed: 0 while a switching belt is stopped for its reversal). */
int belt_direction(const Belt *belt);
float belt_velocity(const Belt *belt);
bool belt_stopped(const Belt *belt);

/* The velocity of the belt under the feet of `body` (px/s, signed), or 0 where there is none. */
float belts_velocity_under(const BeltField *belts, const TileMap *map, Rect body);

/* Carries `body` (standing on the ground) along with the belt under its feet for one tick, stopped by walls like any move; returns the belt's velocity (0 off a belt). */
float belts_carry(const BeltField *belts, const TileMap *map, Body *body);

/* The same, returning how many px it moved along (0 off a belt or against a wall). */
float belts_carry_dx(const BeltField *belts, const TileMap *map, Body *body);

#endif /* BERNIE_BELT_H */
