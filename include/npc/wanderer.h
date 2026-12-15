/*
 * wanderer.h - The Bone Wanderers of Blizzard Pass: tattered skeletons, the pass's basic walkers.
 *
 * A cracked skull, a loose jaw, hollow sockets with a faint teal glow and arms held out in front, shuffling along. WANDERER_PILE_PERCENT of them begin as a heap of bones on the
 * snow (rolled once, at spawn): when he comes within WANDERER_RISE_RANGE_PX the heap shivers and the skeleton rises out of it over WANDERER_RISE_TIME (a heap
 * is scenery until then: nothing hurts or is struck). Up, a wanderer walks at him from WANDERER_NOTICE_PX and shuffles about its post when he is further, and turns round at a ledge or a
 * wall (and, having turned at a ledge while after him, minds the ledge and not him for a moment). The wind speeds it when it walks with the gale and slows it against it
 * (SKELETON_WIND_SHARE of the push). Touching it shoves him like a penguin; every blow breaks it to pieces where it stands and it is back on its feet after SKELETON_REVIVE_TIME (it never leaves the screen); the Icy Sword freezes it (freeze.h).
 * `wanderer_pose` says how it looks (rise, the shuffle's lean, the ice). No SDL.
 */
#ifndef BERNIE_WANDERER_H
#define BERNIE_WANDERER_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/physics.h"
#include "world/tilemap.h"
#include "world/wind.h"

typedef enum WandererState {
    WANDERER_PILE,          /* a heap of bones: nothing yet */
    WANDERER_RISING,        /* getting up out of it */
    WANDERER_WALKING,       /* the shuffle: harmful to touch */
    WANDERER_COLLAPSED      /* struck: it falls to pieces where it stands, lies there SKELETON_REVIVE_TIME and puts itself together again */
} WandererState;

enum {
    WANDERER_EVENT_STEP = 1,        /* a clatter of a step */
    WANDERER_EVENT_RISE = 2,        /* the heap has just begun to rise */
    WANDERER_EVENT_NOTICE = 4,      /* it has just turned on him */
    WANDERER_EVENT_STRUCK = 8,      /* flung by a blow */
    WANDERER_EVENT_FROZEN = 16,
    WANDERER_EVENT_THAWED = 32
};

typedef struct Wanderer {
    bool active;
    WandererState state;
    Body body;
    int facing;             /* -1 or +1 */
    float home_x;           /* the middle of its shuffle */
    float walk_distance;    /* px walked: the shuffle's phase */
    float next_step;        /* px of walking at which the next step sounds */
    float timer;            /* seconds risen (rising), seconds flown (flung) */
    float minding;          /* seconds it ignores him after turning at a ledge */
    bool chasing;           /* it has noticed him (for the groan) */
    float frozen;           /* seconds of ice left (freeze.h) */
    uint8_t events;
} Wanderer;

typedef struct WandererField {
    Wanderer items[MAX_WANDERERS];
} WandererField;

typedef struct WandererPose {
    float rise;             /* 0 a heap .. 1 standing */
    float lean;             /* -1 .. +1: the rock of the shuffle */
    float frozen;           /* 0 not frozen .. 1 just frozen */
    int facing;
    float fall;             /* seconds since it was struck (0 when it was not): the break and its pieces are painted from it */
} WandererPose;

void wanderers_clear(WandererField *wanderers);

/* Puts one with its feet at `feet`: lying in a heap if `pile`. False when full. */
bool wanderers_add(WandererField *wanderers, Vec2 feet, Facing facing, bool pile);

/*
 * Along columns `first_col`..`last_col`, on flat firm floor, WANDERER_GAP_MIN_COLS to WANDERER_GAP_MAX_COLS apart (times `gap_percent`/100) and closing up towards the
 * end (enemy_ramp.h); each begins in a heap with chance WANDERER_PILE_PERCENT. From `seed` (a stream of its own). Returns how many.
 */
int wanderers_place(WandererField *wanderers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);

/* One tick: `target_feet` is where he stands, `wind` pushes (may be NULL: a still day). */
void wanderers_update(WandererField *wanderers, const TileMap *map, Vec2 target_feet, const Wind *wind);

Rect wanderer_rect(const Wanderer *wanderer);

/* Flings every upright wanderer (rising or walking) whose box overlaps `area`, toward `dir`; how many. */
int wanderers_strike(WandererField *wanderers, Rect area, int dir);

/* Freezes every upright wanderer not already frozen whose box overlaps `area`; how many. */
int wanderers_freeze(WandererField *wanderers, Rect area);

/* The walking, unfrozen wanderer touching `body` (the first), or -1. */
int wanderers_touching(const WandererField *wanderers, Rect body);

int wanderers_count(const WandererField *wanderers);

WandererPose wanderer_pose(const Wanderer *wanderer);

#endif /* BERNIE_WANDERER_H */
