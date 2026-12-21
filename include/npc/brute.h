/*
 * brute.h - The Stable Hand Brutes of Reindeer Stables (stage 11, the user's brief: "a hulking stablehand in a leather apron, a patched cap and a rough mask, wielding a heavy hay hook on a chain... a
 * half-second wind-up where the chain whirls overhead... the Brute pauses between swings, which gives Bernie time to move in").
 *
 * It plods about the place it began (BRUTE_PATROL_RADIUS_PX), never off a ledge. When he is in front of it within BRUTE_NOTICE_PX (and about its own level) after BRUTE_COOLDOWN seconds since its last swing,
 * it turns on him and WINDS UP for BRUTE_WINDUP_TIME (the chain whirling overhead: the warning), then SWINGS the hook down in a wide overhead arc for BRUTE_SWING_TIME (the arc covers BRUTE_HOOK_REACH_PX
 * ahead of it and BRUTE_HOOK_UP_PX high: `brute_hook_rect`), then RECOVERS for BRUTE_RECOVER_TIME with the hook dragging: the pause he uses. Its body is harmful to touch at every moment but the fling. It is TOUGH:
 * every blow staggers it (BRUTE_HURT_TIME, the wind-up is broken) and the BRUTE_HITS-th flings it (fling.h: the penguin's arc, out of the screen). The Icy Sword freezes it. `brute_pose` says how it looks now. No SDL.
 */
#ifndef BERNIE_BRUTE_H
#define BERNIE_BRUTE_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum BruteState {
    BRUTE_PLODDING,
    BRUTE_WINDING_UP,       /* the chain whirls over its head: the warning */
    BRUTE_SWINGING,         /* the hook comes down: harmful in its arc */
    BRUTE_RECOVERING,       /* the pause between swings */
    BRUTE_FLUNG             /* the last blow: thrown at once, off the screen */
} BruteState;

enum {
    BRUTE_EVENT_STEP = 1,       /* a heavy step */
    BRUTE_EVENT_WINDUP = 2,     /* the chain begins to whirl */
    BRUTE_EVENT_SWING = 4,      /* the hook comes down */
    BRUTE_EVENT_HIT = 8,        /* a blow staggered it (not the last) */
    BRUTE_EVENT_STRUCK = 16,    /* the last blow: it is flung */
    BRUTE_EVENT_FROZEN = 32,
    BRUTE_EVENT_THAWED = 64
};

typedef struct Brute {
    bool active;
    BruteState state;
    Body body;
    int facing;
    float home_x;
    float walk_distance;
    float next_step;
    float timer;            /* seconds in the state (plodding: since its last swing) */
    int hits;               /* blows taken so far */
    float hurt;             /* seconds of stagger left after a blow */
    float frozen;
    uint8_t events;
} Brute;

typedef struct BruteField {
    FlingScreen screen;
    Brute items[MAX_BRUTES];
} BruteField;

typedef struct BrutePose {
    float whirl;            /* 0 chain hanging .. 1 whirling at full speed over its head (the wind-up) */
    float swing;            /* -1 not swinging; 0..1 how far the hook has come round, over the top (0) to the floor (1) */
    float stride;           /* -1..1: the plod, one beat a step */
    float flinch;           /* 0..1 after a blow */
    float frozen;
    bool flung;
} BrutePose;

void brutes_clear(BruteField *brutes);

bool brutes_add(BruteField *brutes, Vec2 feet, Facing facing);

/* Stands them on flat floor three tiles wide with BRUTE_AIR_ROWS of open air over it along `first_col`..`last_col`, BRUTE_GAP_MIN..MAX apart (times `gap_percent`/100), closing up (enemy_ramp.h). Does not clear. */
int brutes_place(BruteField *brutes, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent, int level_first, int level_last);

/* One tick; `him` is his body (it winds up on him when he is in front of it). */
void brutes_update(BruteField *brutes, const TileMap *map, Rect him);

Rect brute_rect(const Brute *brute);

/* The arc the hook covers while it swings, as a box; false when it is not swinging. */
bool brute_hook_rect(const Brute *brute, Rect *box);

/* A blow in `area`, tossed toward `dir`: staggers it; the BRUTE_HITS-th flings it. How many brutes it touched. */
int brutes_strike(BruteField *brutes, Rect area, int dir);

int brutes_freeze(BruteField *brutes, Rect area);

/* The brute (not flung, not frozen) whose body touches `body`, or -1. */
int brutes_touching(const BruteField *brutes, Rect body);

/* The brute whose hook is in the air over `body`, or -1. */
int brutes_hooking(const BruteField *brutes, Rect body);

int brutes_count(const BruteField *brutes);

BrutePose brute_pose(const Brute *brute);

#endif /* BERNIE_BRUTE_H */
