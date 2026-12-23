/*
 * barrel.[ch] - The wreck's rolling casks, cannonballs and loose crates.
 *
 * While he is on the listing deck (a zone, as the pass's snowballs have) the list sends cargo down the incline: every BARREL_GAP_MIN..MAX seconds one is announced for
 * BARREL_WARN_TIME (a rumble through the planks and a sound only: `barrels_warning`; a dark patch at the right edge was painted too and the user took it for a glitch, 2026-12-18), and then rolls in from just off the right edge along the floor,
 * leftward, speeding up to BARREL_SPEED (the list pulls it). A cask rolls over a step of one row and BURSTS against a taller wall; it drops into a hatch or off the end of a
 * deck and goes on or is gone. It is a hazard to him, and to every creature in its way (game_barrels.h): touching one throws him back like a thorn; a blow (his fist, his sister's, the
 * boomerang, a fireball, the Yo-Yo, the arrow) smashes it where it rolls (BARREL_POP_TIME). The kind (cask, iron cannonball, crate) is rolled once when it is announced. No SDL.
 */
#ifndef BERNIE_BARREL_H
#define BERNIE_BARREL_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/rng.h"
#include "core/tuning.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum BarrelKind {
    BARREL_CASK,
    BARREL_BALL,
    BARREL_CRATE,
    BARREL_KINDS
} BarrelKind;

typedef enum BarrelState {
    BARREL_WARNING,         /* announced: not there yet */
    BARREL_ROLLING,
    BARREL_POPPING          /* smashed, or burst against a wall: falling apart */
} BarrelState;

enum {
    BARREL_EVENT_WARN = 1,      /* the warning has just begun (the rumble) */
    BARREL_EVENT_ENTER = 2,     /* it has just come on screen */
    BARREL_EVENT_POP = 4,       /* a blow smashed it */
    BARREL_EVENT_BURST = 8,     /* it broke against a wall */
    BARREL_EVENT_BOUNCE = 16    /* it hopped a step */
};

typedef struct Barrel {
    bool active;
    BarrelState state;
    BarrelKind kind;
    Body body;
    float timer;            /* seconds in the state */
    float spin;             /* radians turned (the painter) */
    uint8_t events;
    float frozen;           /* seconds held still (stopped time: world/game_time_stop.h) */
} Barrel;

typedef struct BarrelZone {
    int first_col;
    int last_col;
} BarrelZone;

typedef struct BarrelField {
    Rng rng;
    float wait;             /* seconds to the next one (counts down while he is in a zone) */
    BarrelZone zones[MAX_BARREL_ZONES];
    int zone_count;
    Barrel items[MAX_BARRELS];
} BarrelField;

void barrels_init(BarrelField *field, uint32_t seed);

/* Barrels come while his column is in [first_col, last_col]. False when full. */
bool barrels_add_zone(BarrelField *field, int first_col, int last_col);

/* The zone that column `col` is in (index), or -1. */
int barrels_zone_at(const BarrelField *field, int col);

/* One tick, with the screen's world edges and his x. Barrels roll in at `screen_right`. */
void barrels_update(BarrelField *field, const TileMap *map, float screen_left, float screen_right, float target_x);

Rect barrel_rect(const Barrel *barrel);

/* The rolling barrel touching `body` (the first), or -1. */
int barrels_touching(const BarrelField *field, Rect body);

/* Smashes every rolling barrel whose box overlaps `area`; how many. */
int barrels_strike(BarrelField *field, Rect area);

/* 0 .. 1: the warning of the nearest barrel still to come (the rumble, the shadow). */
float barrels_warning(const BarrelField *field);

int barrels_rolling(const BarrelField *field);

#endif /* BERNIE_BARREL_H */
