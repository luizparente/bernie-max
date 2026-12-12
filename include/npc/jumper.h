/*
 * jumper.h - The Jack-in-the-Box Jumpers of the Elf Workshop.
 *
 * A painted toy crate that sits in a belt lane or under a catwalk and does nothing, until he comes near (JUMPER_NEAR_PX): then it RATTLES for JUMPER_RATTLE_TIME (the warning),
 * bursts open as a clown head on a long coiled spring that RISES straight up JUMPER_REACH_PX, HOLDS, FALLS back and rests, and goes round again for as long as he stays near: an
 * ambush with a rhythm. The SPRING is dangerous to touch (it shoves him like a penguin does); the HEAD at the top of it is the weak point: a blow on the head (fist, boomerang,
 * fireball, Yo-Yo) or a somersault landing on it knocks it out for good (and the stomp gives him a bounce, JUMPER_STOMP_BOUNCE). A blow that meets only the spring or the closed crate
 * does nothing. The Icy Sword freezes it where it is (freeze.h). The crate's colour is rolled once at spawn. No SDL.
 */
#ifndef BERNIE_JUMPER_H
#define BERNIE_JUMPER_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum JumperState {
    JUMPER_RESTING,     /* the closed crate */
    JUMPER_RATTLING,    /* shaking: it is about to burst */
    JUMPER_RISING,
    JUMPER_HOLDING,
    JUMPER_FALLING,
    JUMPER_KNOCKED      /* the head has been hit: the whole toy is thrown at once and flies out of the screen (fling.h) */
} JumperState;

enum {
    JUMPER_EVENT_RATTLE = 1,    /* the shaking has begun */
    JUMPER_EVENT_BURST = 2,     /* the lid has flown open */
    JUMPER_EVENT_CLOSE = 4,     /* the spring is back in its crate */
    JUMPER_EVENT_STRUCK = 8,    /* the head was hit */
    JUMPER_EVENT_FROZEN = 16,
    JUMPER_EVENT_THAWED = 32
};

typedef struct Jumper {
    bool active;
    JumperState state;
    Vec2 feet;          /* bottom middle of the crate */
    int colour;         /* 0..JUMPER_COLOURS-1, fixed at spawn */
    float timer;        /* seconds in the state (knocked: the seconds it has flown) */
    int dir;            /* -1 or +1: the way it is flung (away from the blow) */
    Body fly;           /* the crate as it flies (feet follow it) */
    float frozen;
    uint8_t events;
} Jumper;

typedef struct JumperField {
    FlingScreen screen;     /* what is on screen, so that a knocked toy is not gone until it is out of it (set every tick) */
    Jumper items[MAX_JUMPERS];
} JumperField;

typedef struct JumperPose {
    float extension;    /* px the spring is out over the crate: 0 .. JUMPER_REACH_PX */
    float rattle;       /* -1 .. +1: the shake of the crate */
    float lid;          /* 0 shut .. 1 flung open */
    float knocked;      /* 0 .. 1: the head lolling after the blow (1 while it flies) */
    float frozen;
} JumperPose;

void jumpers_clear(JumperField *jumpers);

/* Puts a crate with its feet at `feet`, its colour rolled from `seed`. False when full. */
bool jumpers_add(JumperField *jumpers, Vec2 feet, uint32_t seed);

/* Crates on flat floor (or belt) three tiles wide with JUMPER_AIR_ROWS of open air over it, JUMPER_GAP_MIN_COLS to JUMPER_GAP_MAX_COLS apart (times `gap_percent`/100), closing up along the stage; from `seed`. Returns how many. */
int jumpers_place(JumperField *jumpers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);

/* One tick, `near_x` being where he is (the ones he is not near sleep). */
void jumpers_update(JumperField *jumpers, float near_x);

Rect jumper_crate_rect(const Jumper *jumper);
Rect jumper_spring_rect(const Jumper *jumper);      /* zero-size while it is shut */
Rect jumper_head_rect(const Jumper *jumper);        /* zero-size while it is shut */

/* Knocks out every open jumper whose head overlaps `area`; how many. */
int jumpers_strike(JumperField *jumpers, Rect area);

/* Freezes every jumper whose crate, spring or head overlaps `area` and is not already frozen; how many. */
int jumpers_freeze(JumperField *jumpers, Rect area);

/* The unfrozen open jumper whose spring touches `body`, or -1. */
int jumpers_touching(const JumperField *jumpers, Rect body);

int jumpers_count(const JumperField *jumpers);

JumperPose jumper_pose(const Jumper *jumper);

#endif /* BERNIE_JUMPER_H */
