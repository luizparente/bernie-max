/*
 * swordsman.h - The Bone Swordsmen of Blizzard Pass: skeletons in scraps of rusted armour and a torn cloak, with a chipped sword.
 *
 * It advances steadily on him (from SWORDSMAN_NOTICE_PX; it turns at a ledge or a wall), and once he is within SWORDSMAN_STRIKE_RANGE_PX it stops and holds the sword up
 * for SWORDSMAN_TELEGRAPH_TIME (its outline pulses: a fair warning), then LUNGES a short way (SWORDSMAN_LUNGE_TIME at SWORDSMAN_LUNGE_SPEED: about 27 px) with the blade out
 * in front (the blade reaches SWORDSMAN_BLADE_REACH_PX past its body, and hurts), and stays slow and open for SWORDSMAN_RECOVER_TIME. The wind speeds it with the gale and slows it
 * against (SKELETON_WIND_SHARE of the push), and its cloak streams in it (`swordsman_pose` gives the cloak's lean from the push: the wind's direction at a glance). Touching it
 * shoves him like a penguin; every blow breaks it to pieces where it stands and it is back on its feet after SKELETON_REVIVE_TIME; the Icy Sword freezes it. No SDL.
 */
#ifndef BERNIE_SWORDSMAN_H
#define BERNIE_SWORDSMAN_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/physics.h"
#include "world/tilemap.h"
#include "world/wind.h"

typedef enum SwordsmanState {
    SWORDSMAN_ADVANCING,
    SWORDSMAN_TELEGRAPH,    /* the sword up, standing: the warning */
    SWORDSMAN_LUNGE,        /* the short, fast thrust */
    SWORDSMAN_RECOVER,      /* slow and open after it */
    SWORDSMAN_COLLAPSED     /* struck: in pieces where it stood, back together after SKELETON_REVIVE_TIME */
} SwordsmanState;

enum {
    SWORDSMAN_EVENT_STEP = 1,       /* a clank of armour */
    SWORDSMAN_EVENT_RAISE = 2,      /* the sword goes up */
    SWORDSMAN_EVENT_LUNGE = 4,      /* the thrust */
    SWORDSMAN_EVENT_STRUCK = 8,
    SWORDSMAN_EVENT_FROZEN = 16,
    SWORDSMAN_EVENT_THAWED = 32,
    SWORDSMAN_EVENT_REASSEMBLE = 64 /* the bones begin to knit together again */
};

typedef struct Swordsman {
    bool active;
    SwordsmanState state;
    Body body;
    int facing;
    float home_x;
    float walk_distance;
    float next_step;
    float timer;            /* seconds in the state (the telegraph, the lunge, the recovery; flung: seconds flown) */
    float push;             /* the wind's push on it now (the cloak and the painter read it) */
    float frozen;
    uint8_t events;
} Swordsman;

typedef struct SwordsmanField {
    Swordsman items[MAX_SWORDSMEN];
} SwordsmanField;

typedef struct SwordsmanPose {
    float raise;            /* 0 sword low .. 1 held up (the telegraph) */
    float thrust;           /* 0 .. 1 how far out the blade is (the lunge) */
    float pulse;            /* 0 .. 1 the outline's pulse during the telegraph (0 outside it) */
    float cloak;            /* -1 .. +1: how far the cloak streams (left is negative: the wind blows leftward) */
    float lean;             /* the rock of the march */
    float frozen;
    int facing;
    float fall;             /* seconds since it was struck (0 when it was not) */
} SwordsmanPose;

void swordsmen_clear(SwordsmanField *swordsmen);

bool swordsmen_add(SwordsmanField *swordsmen, Vec2 feet, Facing facing);

/* Along columns `first_col`..`last_col` on flat firm floor, SWORDSMAN_GAP_MIN_COLS to SWORDSMAN_GAP_MAX_COLS apart (times `gap_percent`/100), closing up towards the end. Returns how many. */
int swordsmen_place(SwordsmanField *swordsmen, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);

void swordsmen_update(SwordsmanField *swordsmen, const TileMap *map, Vec2 target_feet, const Wind *wind);

Rect swordsman_rect(const Swordsman *swordsman);

/* The blade's box while it lunges (an empty rect at any other time). */
Rect swordsman_blade_rect(const Swordsman *swordsman);

int swordsmen_strike(SwordsmanField *swordsmen, Rect area, int dir);
int swordsmen_freeze(SwordsmanField *swordsmen, Rect area);

/* The unfrozen swordsman whose body (or lunging blade) touches `body` (the first), or -1. */
int swordsmen_touching(const SwordsmanField *swordsmen, Rect body);

int swordsmen_count(const SwordsmanField *swordsmen);

SwordsmanPose swordsman_pose(const Swordsman *swordsman);

#endif /* BERNIE_SWORDSMAN_H */
