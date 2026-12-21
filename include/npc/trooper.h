/*
 * trooper.h - The Frost Penguin Troopers of Arctic Falls (the user's brief, 2026-12-20).
 *
 * A penguin in a dented tin helmet with a red armband. It MARCHES about the place it began (TROOPER_PATROL_PX); when he comes within TROOPER_SIGHT_PX along its floor it turns to him and LEANS forward
 * for TROOPER_LEAN_TIME (the warning), then belly-SLIDES along the ice at TROOPER_SLIDE_SPEED leaving a snow trail, until TROOPER_SLIDE_TIME, a wall or a ledge ends it, and stops DIZZY for TROOPER_DIZZY_TIME
 * (harmless: stars circle its head). Touching it marching, leaning or sliding shoves him like a penguin (game_troopers.h); every blow FLINGS it (fling.h), a dizzy one too. The Icy Sword freezes it.
 * `trooper_pose` says how it looks now. No SDL.
 */
#ifndef BERNIE_TROOPER_H
#define BERNIE_TROOPER_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum TrooperState {
    TROOPER_MARCHING,
    TROOPER_LEANING,        /* leaning forward: about to slide */
    TROOPER_SLIDING,
    TROOPER_DIZZY,
    TROOPER_FLUNG
} TrooperState;

enum {
    TROOPER_EVENT_STEP = 1,         /* a waddling step */
    TROOPER_EVENT_LEAN = 2,         /* it has begun to lean */
    TROOPER_EVENT_SLIDE = 4,        /* it has begun to slide */
    TROOPER_EVENT_DIZZY = 8,        /* it has stopped, dizzy */
    TROOPER_EVENT_STRUCK = 16,      /* flung by a blow */
    TROOPER_EVENT_FROZEN = 32,
    TROOPER_EVENT_THAWED = 64
};

typedef struct Trooper {
    bool active;
    TrooperState state;
    Body body;
    int facing;
    int variant;            /* 0..2: the helmet's dents and the armband's knot, fixed at spawn */
    float home_x;
    float walk_distance;
    float next_step;
    float timer;            /* seconds in this state (flown, when flung) */
    float frozen;
    uint8_t events;
} Trooper;

typedef struct TrooperField {
    FlingScreen screen;
    Trooper items[MAX_TROOPERS];
} TrooperField;

typedef struct TrooperPose {
    float lean;             /* 0 upright .. 1 leaning right over (sliding holds 1) */
    float legs;             /* -1 .. +1 */
    float dizzy;            /* 0 .. 1: the wobble and the stars (only dizzy) */
    float frozen;
    bool sliding;
} TrooperPose;

void troopers_clear(TrooperField *troopers);
bool troopers_add(TrooperField *troopers, Vec2 feet, Facing facing, uint32_t seed);

/* Troopers along the floor from `first_col` to `last_col`, TROOPER_GAP_MIN_COLS..MAX apart (times `gap_percent`/100, closing up toward the end), on flat floor with TROOPER_AIR_ROWS of air; from `seed`'s own stream. How many. */
int troopers_place(TrooperField *troopers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);

/* One tick; `him` (his body) is what a marching trooper looks for. */
void troopers_update(TrooperField *troopers, const TileMap *map, Rect him);

Rect trooper_rect(const Trooper *trooper);
int troopers_strike(TrooperField *troopers, Rect area, int dir);
int troopers_freeze(TrooperField *troopers, Rect area);

/* The harmful (marching, leaning or sliding), unfrozen trooper touching `body` (the first), or -1. */
int troopers_touching(const TrooperField *troopers, Rect body);
int troopers_count(const TrooperField *troopers);
TrooperPose trooper_pose(const Trooper *trooper);

#endif /* BERNIE_TROOPER_H */
