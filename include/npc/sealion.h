/*
 * sealion.h - The evil sealions of Glimmer Lake: bigger than the biggest penguin, and never gone for good.
 *
 * Two kinds of lair, one creature:
 *   - ON A ROCK: it sleeps on top of a big rock (SEALION_ASLEEP). It wakes by the snowmen's rules (wake.h) when he comes near, heaves up
 *     and roars (WAKING), and charges at him (CHARGING). A blow (fist, somersault, boomerang, fireball) does not send it away: it is knocked back and shakes its head
 *     (STUNNED), then charges again. If he gets out of its sight it stops where it stands and glares (it does not go back to sleep, and it does not leave).
 *   - UNDER THE ICE: it lies in the water under a patch of thin ice (LURKING, unseen). When he walks over the patch or near it, the ice bulges and a dark shape slides under him (WARNING),
 *     then it breaks through (BREACH): it is thrown up out of the water in an arc, the ice gone in an instant, and comes down and charges. One
 *     that falls into the water swims about and breaks the surface again (LURKING again, then WARNING).
 * The Icy Sword freezes it where it stands for FREEZE_SECONDS (freeze.h): nothing moves, nothing hurts.
 * `sealion_pose` is the one answer the painter and the effects draw from. No SDL.
 */
#ifndef BERNIE_SEALION_H
#define BERNIE_SEALION_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/rng.h"
#include "core/tuning.h"
#include "npc/wake.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum SealionPhase {
    SEALION_ASLEEP,     /* on its rock, breathing */
    SEALION_WAKING,     /* heaving up, jaws wide, the roar */
    SEALION_CHARGING,   /* galumphing at him */
    SEALION_STUNNED,    /* knocked back: shaking its head */
    SEALION_LURKING,    /* in the water under the ice, unseen */
    SEALION_WARNING,    /* the ice bulges, a dark shape slides under it */
    SEALION_BREACH      /* thrown up through the ice, in the air */
} SealionPhase;

enum {
    SEALION_EVENT_SNORE = 1,    /* a slow breath out */
    SEALION_EVENT_ROAR = 2,     /* it roars (waking) */
    SEALION_EVENT_STEP = 4,     /* a heavy flipper step */
    SEALION_EVENT_STRUCK = 8,   /* a blow landed */
    SEALION_EVENT_WARN = 16,    /* the ice begins to bulge */
    SEALION_EVENT_BURST = 32,   /* it has broken through: ice flies, water sprays */
    SEALION_EVENT_SPLASH = 64,  /* it has dropped into the water */
    SEALION_EVENT_LAND = 128,   /* it has come down on firm ground */
    SEALION_EVENT_FROZEN = 256,
    SEALION_EVENT_THAWED = 512
};

typedef struct Sealion {
    bool active;
    SealionPhase phase;
    Body body;
    int facing;             /* -1 or +1 */
    Vec2 home;              /* its feet when asleep (its rock), or, under the ice, the middle of its patch at the water's surface */
    int patch_col;          /* an ambusher's patch (the first column), -1 for a sleeper */
    int patch_cols;
    float time;             /* seconds in the phase */
    float clock;            /* seconds since it was made (breathing, the idle sway) */
    float walk_distance;
    float frozen;           /* seconds of ice left (freeze.h) */
    float snore;
    float next_step;        /* walk distance of the next step */
    Waker waker;
    Rng rng;
    unsigned events;
} Sealion;

typedef struct SealionField {
    Sealion items[MAX_SEALIONS];
} SealionField;

typedef struct SealionPose {
    float rise;             /* 0 lying flat .. 1 heaved up on its front flippers (head high) */
    float head_lift;        /* 0 head down .. 1 thrown back */
    float jaw;              /* 0 shut .. 1 wide open */
    float waddle;           /* -1..1: the flippers' step */
    float breathe;          /* 0..1: the flank's slow swell (asleep) */
    float tilt;             /* degrees, + nose down: in the air */
    float shake;            /* -1..1: the stunned head shake */
    float frozen;           /* 0..1 as freeze_amount */
} SealionPose;

void sealions_clear(SealionField *sealions);

/* A sleeper with its feet at `feet` (bottom middle of a rock top). Index, or -1 when full. */
int sealions_add_sleeper(SealionField *sealions, Vec2 feet, uint32_t seed);

/* An ambusher in the water under thin ice columns `col`..`col + cols - 1`. Index, or -1 when full. */
int sealions_add_ambusher(SealionField *sealions, int col, int cols, uint32_t seed);

/*
 * Lays sleepers on the big rocks of `map` (runs of BIG_ROCK_MIN_COLS+ brick columns of one height over ground) and ambushers under its
 * thin ice, from `seed` (a stream of its own), between columns `first_col` and `last_col`. Returns how many.
 */
int sealions_place(SealionField *sealions, const TileMap *map, uint32_t seed, int first_col, int last_col);

/* One tick. `target` is his feet and `target_box` his box (touching a sleeper wakes the late risers); `view_w` is the screen's width. */
void sealions_update(SealionField *sealions, const TileMap *map, Vec2 target, Rect target_box, float view_w);

Rect sealion_rect(const Sealion *sealion);

/* Knocks back every sealion in reach of `area` that can be (not already stunned, lurking or frozen), toward `dir`. How many. */
int sealions_strike(SealionField *sealions, Rect area, int dir);

/* Freezes every visible sealion in reach of `area`. How many. */
int sealions_freeze(SealionField *sealions, Rect area);

/* The sealion that is charging into `body` (the nearest in x), or -1. Asleep, stunned, frozen, hidden ones do not hurt. */
int sealions_touching(const SealionField *sealions, Rect body);

/* Is it in sight (not lurking in the water)? */
bool sealion_visible(const Sealion *sealion);

int sealions_count(const SealionField *sealions);

SealionPose sealion_pose(const Sealion *sealion);

#endif /* BERNIE_SEALION_H */
