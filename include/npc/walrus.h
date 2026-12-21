/*
 * walrus.h - The Walrus Bruisers of Arctic Falls: the tough one.
 *
 * A great tusked walrus that plods about the place it began (WALRUS_PATROL_PX). When he comes within WALRUS_SIGHT_PX along its floor it turns to him and REARS UP on its flippers with a bellow for
 * WALRUS_REAR_TIME (the warning), then SLAMS down: the slam shoves him if he is on the ice within WALRUS_SLAM_REACH_PX and sends a crack across the ice: every thin plate within that reach gives way
 * (game_walruses.h). It rests WALRUS_RECOVER_TIME. It is tough: the first blow only STAGGERS it (WALRUS_STUN_TIME, a bellow of pain; harmless and shielded while it does), the WALRUS_HITS-th FLINGS it (fling.h).
 * Touching it plodding shoves him like a penguin. The Icy Sword freezes it. No SDL.
 */
#ifndef BERNIE_WALRUS_H
#define BERNIE_WALRUS_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum WalrusState {
    WALRUS_PLODDING,
    WALRUS_REARING,         /* up on its flippers, bellowing: the warning */
    WALRUS_SLAMMING,        /* down: the slam (one tick of its events, then it recovers) */
    WALRUS_RECOVERING,
    WALRUS_STUNNED,         /* the first blow: reeling */
    WALRUS_FLUNG
} WalrusState;

enum {
    WALRUS_EVENT_STEP = 1,
    WALRUS_EVENT_REAR = 2,          /* it has reared up and bellowed */
    WALRUS_EVENT_SLAM = 4,          /* it has slammed down (the game cracks the ice and shoves him) */
    WALRUS_EVENT_HURT = 8,          /* a blow staggered it */
    WALRUS_EVENT_STRUCK = 16,       /* flung by the last blow */
    WALRUS_EVENT_FROZEN = 32,
    WALRUS_EVENT_THAWED = 64
};

typedef struct Walrus {
    bool active;
    WalrusState state;
    Body body;
    int facing;
    int hits_left;
    int variant;            /* 0..1: its hide, fixed at spawn */
    float home_x;
    float walk_distance;
    float next_step;
    float timer;
    float frozen;
    uint8_t events;
} Walrus;

typedef struct WalrusField {
    FlingScreen screen;
    Walrus items[MAX_WALRUSES];
} WalrusField;

typedef struct WalrusPose {
    float rear;             /* 0 down .. 1 reared right up */
    float slam;             /* 1 at the slam, fading to 0 as it recovers (the squash) */
    float stun;             /* 0 .. 1: reeling (only stunned) */
    float legs;             /* -1 .. +1 */
    float frozen;
} WalrusPose;

void walruses_clear(WalrusField *walruses);
bool walruses_add(WalrusField *walruses, Vec2 feet, Facing facing, uint32_t seed);

/* Walruses along the floor from `first_col` to `last_col`, WALRUS_GAP_MIN_COLS..MAX apart (times `gap_percent`/100), on flat floor with WALRUS_AIR_ROWS of air; from `seed`'s own stream. How many. */
int walruses_place(WalrusField *walruses, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);

void walruses_update(WalrusField *walruses, const TileMap *map, Rect him);

Rect walrus_rect(const Walrus *walrus);

/* A blow on every walrus overlapping `area`: the first staggers (WALRUS_EVENT_HURT), the last flings (toward `dir`). How many were struck either way. */
int walruses_strike(WalrusField *walruses, Rect area, int dir);
int walruses_freeze(WalrusField *walruses, Rect area);

/* The plodding, rearing or recovering, unfrozen walrus touching `body` (the first), or -1. */
int walruses_touching(const WalrusField *walruses, Rect body);
int walruses_count(const WalrusField *walruses);
WalrusPose walrus_pose(const Walrus *walrus);

#endif /* BERNIE_WALRUS_H */
