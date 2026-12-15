/*
 * archer.h - The Bone Archers of Blizzard Pass: hooded skeletons on the ledges and rocky outcrops, with a bow of frozen sinew.
 *
 * While he is within ARCHER_RANGE_PX of one (and not too far above or below) it turns to face him and, ARCHER_FIRST_DELAY after seeing him and then every `gap`
 * seconds (its own rhythm, rolled once at spawn), DRAWS: the bow comes back and its eye sockets glow for ARCHER_DRAW_TIME (the warning), then it fires ONE arrow aimed at him.
 * The wind bends the arrow's flight (it gains ARROW_WIND_PULL px/s of sideways speed per px/s of push, every second it flies), so a shot drifts unless he reads the gusts.
 * An arrow that hits him knocks him back (a shove); one that misses sticks in the snow, the ground or a wall for ARROW_STICK_TIME as scenery and then is gone. Touching the archer
 * shoves him like a penguin; every blow breaks it to pieces where it stands and it is back on its feet after SKELETON_REVIVE_TIME; the Icy Sword freezes it, and a frozen archer does not draw. No SDL.
 */
#ifndef BERNIE_ARCHER_H
#define BERNIE_ARCHER_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/physics.h"
#include "world/tilemap.h"
#include "world/wind.h"

typedef enum ArcherState {
    ARCHER_WATCHING,        /* on its ledge: swaying a little, aims when he is in range */
    ARCHER_DRAWING,         /* the bow drawn, the eyes aglow: the shot comes when it ends */
    ARCHER_COLLAPSED        /* struck: in pieces where it stood, back together after SKELETON_REVIVE_TIME */
} ArcherState;

enum {
    ARCHER_EVENT_DRAW = 1,      /* the bow comes back and the eyes light */
    ARCHER_EVENT_FIRE = 2,      /* the arrow leaves */
    ARCHER_EVENT_STRUCK = 4,
    ARCHER_EVENT_FROZEN = 8,
    ARCHER_EVENT_THAWED = 16,
    ARCHER_EVENT_REASSEMBLE = 32    /* the bones begin to knit together again */
};

typedef struct Archer {
    bool active;
    ArcherState state;
    Vec2 feet;
    int facing;
    float countdown;        /* seconds to the next draw (runs only while he is in range) */
    float gap;              /* seconds between its shots: its own */
    float timer;            /* seconds in the state (drawing; flung: seconds flown) */
    float recoil;           /* seconds since the last shot */
    float frozen;
    uint8_t events;
} Archer;

enum {
    ARROW_EVENT_HIT = 1,        /* it struck him */
    ARROW_EVENT_STUCK = 2,      /* it stuck in the snow or a wall */
    ARROW_EVENT_BLOCKED = 4     /* it flew into the staff's bubble and was turned to sparks */
};

typedef struct Arrow {
    bool active;
    Vec2 pos;               /* the head */
    Vec2 vel;
    float age;
    uint8_t events;
} Arrow;

typedef struct StuckArrow {
    bool active;
    Vec2 pos;               /* where the head went in */
    float angle;            /* radians, the way it was flying */
    float life;             /* seconds left */
} StuckArrow;

typedef struct ArcherField {
    Archer items[MAX_ARCHERS];
    Arrow arrows[MAX_ARROWS];
    StuckArrow stuck[MAX_STUCK_ARROWS];
} ArcherField;

typedef struct ArcherPose {
    int facing;
    float draw;             /* 0 bow slack .. 1 fully drawn */
    float glow;             /* 0 .. 1: the eye sockets while it draws */
    float kick;             /* 0 at rest .. 1 the instant of the shot */
    float frozen;
    float fall;             /* seconds since it was struck (0 when it was not) */
} ArcherPose;

void archers_clear(ArcherField *archers);

/* Stands one on its ledge with its feet at `feet`, its rhythm rolled from `seed`. False when full. */
bool archers_add(ArcherField *archers, Vec2 feet, Facing facing, uint32_t seed);

/* Along columns `first_col`..`last_col`: on the tops of ledges and rocks (bone_ground.h), ARCHER_GAP_MIN_COLS to ARCHER_GAP_MAX_COLS apart (times `gap_percent`/100), closing up towards the end. Returns how many. */
int archers_place(ArcherField *archers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);

/* One tick: `target_feet` is where he stands and `body` his box; gives how many arrows struck him. `wind` may be NULL. */
int archers_update(ArcherField *archers, const TileMap *map, Vec2 target_feet, Rect body, const Wind *wind);

Rect archer_rect(const Archer *archer);

int archers_strike(ArcherField *archers, Rect area, int dir);
int archers_freeze(ArcherField *archers, Rect area);
int archers_touching(const ArcherField *archers, Rect body);
int archers_count(const ArcherField *archers);
int archers_arrows_flying(const ArcherField *archers);
int archers_arrows_stuck(const ArcherField *archers);

ArcherPose archer_pose(const Archer *archer);

/* The staff's bubble: every arrow in flight whose head is inside the circle round (`x`, `y`) of `radius` px is stopped (ARROW_EVENT_BLOCKED, for the sound and the sparks). Returns how many. */
int archers_block_arrows(ArcherField *archers, float x, float y, float radius);

#endif /* BERNIE_ARCHER_H */
