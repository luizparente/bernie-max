/*
 * scarecrow.h - The Straw Scarecrows of Reindeer Stables (the user's brief: "a tall, lopsided scarecrow stuffed with straw, with a burlap head, button eyes, a crooked stitched grin and a battered hat...
 * it shuffles along floors and platforms, reversing at ledges, with a pitchfork held out in front. Loose straw streams from its sleeves as it walks").
 *
 * It shuffles about the place it began (SCARECROW_PATROL_RADIUS_PX), never off a ledge. When he is in front of it within SCARECROW_NOTICE_PX (and about its own level) after SCARECROW_COOLDOWN seconds, it
 * RAISES the fork for SCARECROW_TELEGRAPH_TIME (the tines glint: the warning), then LUNGES for SCARECROW_LUNGE_TIME (a stab and a lurch: the fork reaches SCARECROW_FORK_REACH_PX past its front: harmful),
 * then RECOVERS. Its body is harmful to touch. One blow of any kind flings it (fling.h: the penguin's arc). The Icy Sword freezes it. Its hat and patches (`variant`) are rolled once at spawn. No SDL.
 */
#ifndef BERNIE_SCARECROW_H
#define BERNIE_SCARECROW_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum ScarecrowState {
    SCARECROW_SHUFFLING,
    SCARECROW_RAISING,      /* the fork comes up, the tines glint: the warning */
    SCARECROW_LUNGING,      /* it stabs and lurches forward: the fork is harmful */
    SCARECROW_RECOVERING,
    SCARECROW_FLUNG         /* struck: thrown at once, off the screen */
} ScarecrowState;

enum {
    SCARECROW_EVENT_STEP = 1,       /* a rustling shuffle */
    SCARECROW_EVENT_RAISE = 2,      /* the fork comes up */
    SCARECROW_EVENT_LUNGE = 4,      /* the stab */
    SCARECROW_EVENT_STRUCK = 8,     /* flung by a blow */
    SCARECROW_EVENT_FROZEN = 16,
    SCARECROW_EVENT_THAWED = 32
};

typedef struct Scarecrow {
    bool active;
    ScarecrowState state;
    Body body;
    int facing;
    int variant;            /* 0..SCARECROW_VARIANTS-1: hat and patches, fixed at spawn */
    float home_x;
    float walk_distance;
    float next_step;
    float timer;            /* seconds in the state (shuffling: since its last lunge) */
    float frozen;
    uint8_t events;
} Scarecrow;

typedef struct ScarecrowField {
    FlingScreen screen;
    Scarecrow items[MAX_SCARECROWS];
} ScarecrowField;

typedef struct ScarecrowPose {
    float stride;           /* -1..1: the shuffle, one beat a step (the lopsided lurch) */
    float raise;            /* 0 fork out in front .. 1 fork cocked back (the warning), -1 thrust forward (the lunge) */
    float glint;            /* 0..1 how bright the tines flash (only while raising) */
    float frozen;
    bool flung;
} ScarecrowPose;

void scarecrows_clear(ScarecrowField *scarecrows);

/* Stands one with its feet at `feet`; its look from `seed`. False when the field is full. */
bool scarecrows_add(ScarecrowField *scarecrows, Vec2 feet, Facing facing, uint32_t seed);

/* Stands them on flat floor three tiles wide with SCARECROW_AIR_ROWS of open air over it along `first_col`..`last_col`, SCARECROW_GAP_MIN..MAX apart (times `gap_percent`/100), closing up (enemy_ramp.h). Does not clear. */
int scarecrows_place(ScarecrowField *scarecrows, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent, int level_first, int level_last);

void scarecrows_update(ScarecrowField *scarecrows, const TileMap *map, Rect him);

Rect scarecrow_rect(const Scarecrow *scarecrow);

/* The fork while it lunges: the box ahead of its front; false when it is not lunging. */
bool scarecrow_fork_rect(const Scarecrow *scarecrow, Rect *box);

/* Flings every scarecrow whose box overlaps `area`, toward `dir`; how many. */
int scarecrows_strike(ScarecrowField *scarecrows, Rect area, int dir);

int scarecrows_freeze(ScarecrowField *scarecrows, Rect area);

/* The scarecrow (not flung, not frozen) touching `body` with its body or its lunging fork, or -1. */
int scarecrows_touching(const ScarecrowField *scarecrows, Rect body);

int scarecrows_count(const ScarecrowField *scarecrows);

ScarecrowPose scarecrow_pose(const Scarecrow *scarecrow);

#endif /* BERNIE_SCARECROW_H */
