/*
 * roller.[ch] - The Elf Workshop's rolling toys and the chutes they drop from.
 *
 * A CHUTE is a toy-pipe in the wall over the floor, with a flat run under it: every ROLLER_PERIOD seconds, while the screen is near, it lets one toy go. The toy (a marble,
 * a ball or a wheel: three sizes, rolled once when it drops) falls to the floor and rolls along it at ROLLER_SPEED towards the way the chute faces, carried too by any belt it
 * rolls over (game_belts.h). It bounces off a wall back the other way and rolls off the edge of a pit to be gone; it is jumpable (the wheel, the tallest, is 14 px) and a blow pops it. Touching
 * one shoves him as a penguin does (game_rollers.h). The belts and the creatures place their own streams: the chutes have one of their own. No SDL.
 */
#ifndef BERNIE_ROLLER_H
#define BERNIE_ROLLER_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef struct Chute {
    bool active;
    Vec2 mouth;         /* where a toy comes out: x is the middle, y the bottom of the pipe */
    int dir;            /* -1 or +1: the way the toys roll */
    float timer;        /* seconds towards the next toy */
    uint8_t events;
} Chute;

enum {
    CHUTE_EVENT_DROP = 1        /* a toy has just come out */
};

typedef struct Roller {
    bool active;
    Body body;
    int kind;           /* 0 marble, 1 ball, 2 wheel */
    int dir;
    float spin;         /* radians turned: for the painter */
    float popped;       /* seconds since a blow popped it; 0 = whole */
    uint8_t events;
    float frozen;           /* seconds held still (stopped time: world/game_time_stop.h) */
} Roller;

enum {
    ROLLER_EVENT_POP = 1,       /* a blow popped it */
    ROLLER_EVENT_BOUNCE = 2     /* it hit a wall and turned */
};

typedef struct RollerField {
    Chute chutes[MAX_CHUTES];
    Roller items[MAX_ROLLERS];
} RollerField;

void rollers_clear(RollerField *rollers);

/* Puts a chute whose mouth is at `mouth`, the toys rolling `dir`. False when full. */
bool rollers_add_chute(RollerField *rollers, Vec2 mouth, int dir, float phase);

/* Lets one toy go from chute `index` (its kind rolled from `seed`). False when the field is full or there is no such chute. */
bool rollers_drop(RollerField *rollers, int index, uint32_t seed);

/*
 * Chutes on flat floor (a run of CHUTE_RUN_COLS with the pipe's three rows of open air over it) in columns `first_col`..`last_col`, CHUTE_GAP_MIN_COLS to CHUTE_GAP_MAX_COLS
 * apart (times `gap_percent`/100); from `seed` (a stream of its own). Returns how many.
 */
int rollers_place(RollerField *rollers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);

/* One tick: the chutes count down and drop while the screen (`near_x` to `far_x`, px) is near, the toys roll. */
void rollers_update(RollerField *rollers, const TileMap *map, float near_x, float far_x, uint32_t seed);

Rect roller_rect(const Roller *roller);

/* Pops every whole toy whose box overlaps `area`; how many. */
int rollers_strike(RollerField *rollers, Rect area);

/* The whole toy touching `body` (the first), or -1. */
int rollers_touching(const RollerField *rollers, Rect body);

int rollers_count(const RollerField *rollers);

/* How many chutes there are. */
int rollers_chutes(const RollerField *rollers);

#endif /* BERNIE_ROLLER_H */
