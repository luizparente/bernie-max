/*
 * crusher.h - The Candy Cane Crushers of Gingerbread Village.
 *
 * A giant red-and-white candy cane that hops on its point like a pogo stick, taller than Bernie, standing guard on the banks of the syrup falls. It crouches
 * (CRUSHER_CROUCH_TIME), springs up (CRUSHER_HOP_SPEED), drifting toward him when he is within CRUSHER_SIGHT_PX, and where its point comes down a SHOCKWAVE runs
 * along the street each way (CRUSHER_SHOCK_SPEED, CRUSHER_SHOCK_RANGE_PX, a low ripple: he jumps it). Its landing is timed at the pace of its crouch, never
 * quicker, but it is out of step with the street's other creatures: awkward, not unfair. Touching it, or its shockwave, shoves him like a penguin does.
 * It is tough: CRUSHER_HP hits break it (any blow, the fist, the somersault, the boomerang, a fireball; one hit at a time, it flashes for
 * CRUSHER_HIT_FLASH after each), and a broken one is flung away in candy bits, along the penguin's arc (fling.h) and out of the screen. The Icy Sword freezes it (freeze.h) where it stands.
 *
 * `crusher_pose` says how it looks now (the squash and stretch of the hop, the flash of a hit, how it leans, the ice): the painter and the effects
 * draw from that one answer. No SDL.
 */
#ifndef BERNIE_CRUSHER_H
#define BERNIE_CRUSHER_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum CrusherState {
    CRUSHER_CROUCHING,      /* on its point, gathering for the next hop */
    CRUSHER_HOPPING,        /* in the air */
    CRUSHER_FLUNG           /* broken: flies off in bits */
} CrusherState;

/* What happened in the last tick (bits of Crusher.events), for the effects and the sounds. */
enum {
    CRUSHER_EVENT_HOP = 1,      /* it has just sprung up */
    CRUSHER_EVENT_LAND = 2,     /* its point has come down: the shockwaves are off */
    CRUSHER_EVENT_HIT = 4,      /* a blow that did not break it */
    CRUSHER_EVENT_BROKEN = 8,   /* the blow that did */
    CRUSHER_EVENT_FROZEN = 16,
    CRUSHER_EVENT_THAWED = 32
};

typedef struct Crusher {
    bool active;
    CrusherState state;
    Body body;
    int facing;             /* -1 or +1: which way the hook of its crook points and it drifts */
    int hp;
    float home_x;           /* the middle of its patch */
    float timer;            /* seconds in the state (the crouch; the flight) */
    float flash;            /* seconds of the hit flash left */
    float frozen;           /* seconds of ice left (freeze.h); 0 = not frozen */
    uint8_t events;
} Crusher;

typedef struct Shockwave {
    bool active;
    float x;                /* its middle */
    float y;                /* the street's surface */
    int dir;                /* -1 or +1 */
    float travelled;        /* px so far */
} Shockwave;

typedef struct CrusherField {
    FlingScreen screen;     /* what is on screen, so that a broken crusher is not gone until it is out of it (set every tick) */
    Crusher items[MAX_CRUSHERS];
    Shockwave shocks[MAX_SHOCKWAVES];
} CrusherField;

typedef struct CrusherPose {
    float stretch;          /* -1 crouched (squashed down on its point) .. +1 stretched in the air */
    float flash;            /* 0 .. 1: the hit flash */
    float frozen;           /* 0 not frozen .. 1 just frozen */
    int facing;
} CrusherPose;

void crushers_clear(CrusherField *crushers);

/* Stands one on its point with its feet at `feet`. False when the field is full. */
bool crushers_add(CrusherField *crushers, Vec2 feet, Facing facing);

/*
 * Crushers on flat street five tiles wide with CRUSHER_AIR_ROWS of open air over it and a syrup pit within CRUSHER_BANK_COLS, in columns `first_col`..`last_col`,
 * CRUSHER_GAP_MIN_COLS to CRUSHER_GAP_MAX_COLS apart (times `gap_percent`/100), closing up towards the end (enemy_ramp.h). From `seed` (a stream of its own). Returns how many.
 */
int crushers_place(CrusherField *crushers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);

/* One tick, `target_x` being his middle (they look at him from CRUSHER_SIGHT_PX). */
void crushers_update(CrusherField *crushers, const TileMap *map, float target_x);

Rect crusher_rect(const Crusher *crusher);

/* A blow on every crusher (not flung, not flashing) whose box overlaps `area`, `dir` the way it flies if broken: one hit each; how many were hit. */
int crushers_hit(CrusherField *crushers, Rect area, int dir);

/* Freezes every crusher (not flung or frozen) whose box overlaps `area`; how many. */
int crushers_freeze(CrusherField *crushers, Rect area);

/* The crusher touching `body` that is not frozen or flung (the first), or -1. */
int crushers_touching(const CrusherField *crushers, Rect body);

/* The shockwave touching `body` (the first), or -1; its direction is shocks[i].dir. */
int crushers_shock_touching(const CrusherField *crushers, Rect body);

int crushers_count(const CrusherField *crushers);
int crushers_shocks_running(const CrusherField *crushers);

CrusherPose crusher_pose(const Crusher *crusher);

#endif /* BERNIE_CRUSHER_H */
