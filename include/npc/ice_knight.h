/*
 * ice_knight.h - The Ice Knights of the Snow Fort: the tough, charging ones.
 *
 * A tall suit of faceted ice armour with a plumed helmet, glowing eye slits, a heavy tower shield with the Baron's heraldry and a lance, frost mist leaking from its joints. It stands guard about its post
 * (KNIGHT_PATROL_PX) and marches slowly. When he is within KNIGHT_SIGHT_PX ahead of it (and level, KNIGHT_SIGHT_LEVEL_PX) it turns to him, plants its feet and lowers the shield for KNIGHT_WINDUP_TIME with a
 * scraping sound (WINDUP: the telegraph), then CHARGES in a long, powerful rush (KNIGHT_CHARGE_SPEED, at most KNIGHT_CHARGE_MAX_TIME: a wall or a ledge stops it sooner, it never charges off an edge), and then
 * stands panting (RECOVER, KNIGHT_RECOVER_TIME). It is tough: KNIGHT_HITS blows: the first cracks its shield and staggers it (STAGGERED, KNIGHT_STAGGER_TIME: no charge), the second FLINGS it (fling.h) like
 * every other creature. A touch always shoves him (a charge harder is the same shove, game_ice_knights.h). The Icy Sword freezes it. `knight_pose` says how it looks now. No SDL.
 */
#ifndef BERNIE_ICE_KNIGHT_H
#define BERNIE_ICE_KNIGHT_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum KnightState {
    KNIGHT_GUARD,           /* on post: marching slowly about it, or standing in its breath */
    KNIGHT_WINDUP,          /* the shield lowered, the feet planted: the telegraph */
    KNIGHT_CHARGE,          /* the rush */
    KNIGHT_RECOVER,         /* panting after the rush */
    KNIGHT_STAGGERED,       /* a first blow: the shield cracked, it reels */
    KNIGHT_FLUNG            /* struck twice: thrown at once, through everything and out of the screen */
} KnightState;

/* What happened in the last tick (bits of IceKnight.events), for the effects and the sounds. */
enum {
    KNIGHT_EVENT_STEP = 1,      /* an armoured step */
    KNIGHT_EVENT_WINDUP = 2,    /* the shield goes down: the scrape */
    KNIGHT_EVENT_CHARGE = 4,    /* the rush begins */
    KNIGHT_EVENT_CRACKED = 8,   /* the first blow: the shield cracks */
    KNIGHT_EVENT_STRUCK = 16,   /* the second blow: flung */
    KNIGHT_EVENT_FROZEN = 32,   /* the Icy Sword has just frozen it */
    KNIGHT_EVENT_THAWED = 64    /* it is let go */
};

typedef struct IceKnight {
    bool active;
    KnightState state;
    Body body;
    int facing;             /* -1 or +1 */
    int hits_left;          /* blows it still takes before it is flung */
    float home_x;           /* the middle of its post */
    float walk_distance;    /* px marched: the legs' phase */
    float next_step;
    float timer;            /* seconds in the state, or flown (flung) */
    float frozen;           /* seconds of ice left (freeze.h) */
    uint8_t events;
} IceKnight;

typedef struct IceKnightField {
    FlingScreen screen;
    IceKnight items[MAX_ICE_KNIGHTS];
} IceKnightField;

typedef struct KnightPose {
    float legs;             /* -1 .. +1 */
    float shield;           /* 0 shield up (guarding) .. 1 lowered fully: the windup's build, held through the charge */
    float charge;           /* 0 .. 1: how far into the rush (the lance levelled, the body leaning) */
    float mist;             /* 0 .. 1: how hard the breath and the joints steam (it is hardest panting after a rush) */
    float stagger;          /* 0 .. 1: the reel after a first blow, easing back */
    bool cracked;           /* the shield carries the crack of a first blow */
    float frozen;           /* 0 not frozen .. 1 just frozen */
} KnightPose;

void ice_knights_clear(IceKnightField *field);

/* Puts one on post with its feet at `feet`. False when the field is full. */
bool ice_knights_add(IceKnightField *field, Vec2 feet, Facing facing);

/* Knights along the floor in columns `first_col`..`last_col`: on firm flat floor three tiles wide with KNIGHT_AIR_ROWS of open air over it, KNIGHT_GAP_MIN_COLS to KNIGHT_GAP_MAX_COLS apart (times `gap_percent`/100). Returns how many. */
int ice_knights_place(IceKnightField *field, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);

/* One tick; `him` is his body. */
void ice_knights_update(IceKnightField *field, const TileMap *map, Rect him);

Rect ice_knight_rect(const IceKnight *knight);

/* A blow over `area` toward `dir`: the first on a knight cracks its shield and staggers it, the second flings it; how many it landed on. */
int ice_knights_strike(IceKnightField *field, Rect area, int dir);

int ice_knights_freeze(IceKnightField *field, Rect area);

/* The unfrozen knight touching `body` (the first), or -1. */
int ice_knights_touching(const IceKnightField *field, Rect body);

int ice_knights_count(const IceKnightField *field);

KnightPose knight_pose(const IceKnight *knight);

#endif /* BERNIE_ICE_KNIGHT_H */
