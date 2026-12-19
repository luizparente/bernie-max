/*
 * scuttler.h - The Barnacle Scuttlers of the Icebound Wreck.
 *
 * A big crab that lives in a hollowed-out cannonball shell crusted with barnacles and frost, scuttling sideways on blue-white legs with one oversized claw. It patrols the decks and
 * the ledges about the place it began (SCUTTLER_PATROL_PX), and where it reaches the end of its patrol, a wall or a ledge it TUCKS its legs in and RATTLES for SCUTTLER_TUCK_TIME (the warning that
 * it is about to turn: a touch while it rattles still shoves him) and then goes the other way (a wall turns it exactly once: it leaves the wall, it never rattles against it for ever, 2026-12-18 bug) : it never scuttles off an edge. On the glazed planks the list slides it (LIST_SLIDE_SHARE of the push
 * the deck gives everything on it), so a crab on ice gains on him going left and loses going right. It is blue or pale green, rolled once at spawn. In the SECOND HALF of the stage SCUTTLER_BURY_PERCENT of them (rolled once at spawn) lie BURIED in the floor: when he comes within SCUTTLER_AMBUSH_REACH_PX
 * the snow heaves (TREMBLING, SCUTTLER_TREMBLE_TIME), then the crab bursts out (RISING, SCUTTLER_RISE_TIME) and scuttles about the place it came up like any other (a buried or trembling one cannot be hit, touched or frozen). Touching it shoves him like a penguin
 * (game_scuttlers.h); every blow FLINGS it (fling.h: the penguin's arc, out past the edge of the screen), a somersault that lands on it too. The Icy Sword freezes it where it stands.
 *
 * `scuttler_pose` says how it looks now (the scuttle's phase, the tuck, the ice): the painter and the effects draw from that one answer. No SDL.
 */
#ifndef BERNIE_SCUTTLER_H
#define BERNIE_SCUTTLER_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/listing.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum ScuttlerState {
    SCUTTLER_SCUTTLING,     /* the patrol: harmful to touch */
    SCUTTLER_TUCKED,        /* legs in, rattling, about to turn */
    SCUTTLER_FLUNG,         /* struck: thrown at once, through everything and out of the screen */
    SCUTTLER_BURIED,        /* under the floor, waiting for him */
    SCUTTLER_TREMBLING,     /* the snow over it heaves: the warning */
    SCUTTLER_RISING         /* bursting out of the floor */
} ScuttlerState;

/* What happened in the last tick (bits of Scuttler.events), for the effects and the sounds. */
enum {
    SCUTTLER_EVENT_STEP = 1,        /* a click of its legs */
    SCUTTLER_EVENT_TUCK = 2,        /* it has tucked in and begun to rattle */
    SCUTTLER_EVENT_STRUCK = 4,      /* flung by a blow */
    SCUTTLER_EVENT_FROZEN = 8,      /* the Icy Sword has just frozen it */
    SCUTTLER_EVENT_THAWED = 16,     /* it is let go */
    SCUTTLER_EVENT_TREMBLE = 32,    /* the snow over a buried one has begun to heave */
    SCUTTLER_EVENT_BURST = 64       /* it has burst out of the floor: chips and snow fly */
};

typedef struct Scuttler {
    bool active;
    ScuttlerState state;
    Body body;
    int facing;             /* -1 or +1: the way it is going (the big claw is on the front) */
    int variant;            /* 0 blue, 1 pale green: fixed at spawn */
    float home_x;           /* the middle of its patrol */
    float walk_distance;    /* px scuttled: the legs' phase */
    float next_step;        /* px of walking at which the next click sounds */
    float timer;            /* seconds tucked, or flown (flung) */
    float frozen;           /* seconds of ice left (freeze.h); 0 = not frozen */
    uint8_t events;
} Scuttler;

typedef struct ScuttlerField {
    FlingScreen screen;     /* what is on screen, so that a flung crab is not gone until it is out of it (set every tick) */
    Scuttler items[MAX_SCUTTLERS];
} ScuttlerField;

typedef struct ScuttlerPose {
    float legs;             /* -1 .. +1: which side's legs are forward */
    float tuck;             /* 0 scuttling .. 1 fully tucked (the legs in, the shell down) */
    float rattle;           /* -1 .. +1: the shiver of the rattle (0 unless tucked) */
    float frozen;           /* 0 not frozen .. 1 just frozen */
    float rise;             /* 0 under the floor .. 1 wholly out (a buried crab is 0, a rising one climbs, every other is 1) */
    float heave;            /* 0 .. 1: how hard the snow over it is heaving (only while trembling) */
} ScuttlerPose;

void scuttlers_clear(ScuttlerField *scuttlers);

/* Puts one standing with its feet at `feet`, its colour rolled from `seed`. False when the field is full. */
bool scuttlers_add(ScuttlerField *scuttlers, Vec2 feet, Facing facing, uint32_t seed);

/*
 * Scuttlers along the floor in columns `first_col`..`last_col`: on firm flat floor three tiles wide with SCUTTLER_AIR_ROWS of open air over it,
 * SCUTTLER_GAP_MIN_COLS to SCUTTLER_GAP_MAX_COLS apart (times `gap_percent`/100), closing up towards the end (enemy_ramp.h), from `seed` (a stream of its own). Returns how many.
 */
int scuttlers_place(ScuttlerField *scuttlers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);

/* One tick. `listing` (may be NULL) slides the ones on ice; `him` (his body) sets off the buried ones that he comes near. */
void scuttlers_update(ScuttlerField *scuttlers, const TileMap *map, const Listing *listing, Rect him);

Rect scuttler_rect(const Scuttler *scuttler);

/* Flings every scuttler whose box overlaps `area`, toward `dir` (-1 or +1); how many. */
int scuttlers_strike(ScuttlerField *scuttlers, Rect area, int dir);

/* Freezes every scuttler not already frozen whose box overlaps `area`; how many. */
int scuttlers_freeze(ScuttlerField *scuttlers, Rect area);

/* The scuttling or tucked, unfrozen scuttler touching `body` (the first), or -1. */
int scuttlers_touching(const ScuttlerField *scuttlers, Rect body);

int scuttlers_count(const ScuttlerField *scuttlers);

ScuttlerPose scuttler_pose(const Scuttler *scuttler);

#endif /* BERNIE_SCUTTLER_H */
