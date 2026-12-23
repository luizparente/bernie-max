/*
 * catapult.[ch] - The Snow Fort's catapult terraces: a wooden throwing arm on a block of snow brick, lobbing snowballs down onto the walkway.
 *
 * While he is between CATAPULT_MIN_RANGE_PX and CATAPULT_RANGE_PX before it, a catapult winds its arm back (CATAPULT_CREAK_TIME: it creaks and a puff of snow shows), picks the
 * ground where he stands as its target and lets go: the ball flies for CATAPULT_FLIGHT_TIME on an arc, and a falling-shadow marker shows on the target from the moment it is aimed.
 * Where it lands it bursts for CATAPULT_BURST_TIME; the burst shoves him inside CATAPULT_BURST_RADIUS_PX (a shove, not a death). It fires again after CATAPULT_GAP_MIN_S..MAX_S. A
 * blow on the machine breaks it for good (the fist reaches it from the terrace; a fireball or the shield's dash from below). Placed from a stream of its own. No SDL.
 */
#ifndef BERNIE_CATAPULT_H
#define BERNIE_CATAPULT_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/rng.h"
#include "core/tuning.h"
#include "world/tilemap.h"

typedef enum CatapultState {
    CATAPULT_IDLE,          /* the arm is down, waiting for him */
    CATAPULT_CREAKING,      /* winding back: the warning */
    CATAPULT_FLINGING,      /* the arm swings through and the ball is in the air */
    CATAPULT_BROKEN
} CatapultState;

enum {
    CATAPULT_EVENT_CREAK = 1,   /* it began to wind */
    CATAPULT_EVENT_LAUNCH = 2,  /* it let go */
    CATAPULT_EVENT_LAND = 4,    /* the ball burst */
    CATAPULT_EVENT_BREAK = 8    /* a blow broke it */
};

typedef struct Catapult {
    bool active;
    CatapultState state;
    float x;                /* the middle of the machine */
    float feet;             /* the top of its terrace (y) */
    float timer;            /* seconds in the state; idle: until the next shot may begin */
    float target_x;         /* where the ball will land (aimed when the arm starts to wind) */
    float target_y;         /* the floor there */
    Vec2 ball;              /* the ball's middle in the air */
    bool ball_flying;
    float burst;            /* seconds the burst still lasts (0 = none) */
    bool burst_harmless;    /* it burst on him or on his raised shield: the splash does not shove a second time */
    uint8_t events;
    float frozen;           /* seconds held still (stopped time: world/game_time_stop.h) */
    Rng rng;                /* its own stream: the gaps between shots */
} Catapult;

typedef struct CatapultField {
    Catapult items[MAX_CATAPULTS];
} CatapultField;

void catapults_clear(CatapultField *field);

/* Stands one with its terrace's top at y `feet`, in the middle x. False when full. */
bool catapults_add(CatapultField *field, float x, float feet, uint32_t seed);

/*
 * Terraces along columns `first_col`..`last_col` of `map` on flat firm floor with air over it, about CATAPULT_GAP_COLS apart (a stream of `seed`): each gets a block of brick
 * CATAPULT_TERRACE_COLS x CATAPULT_TERRACE_ROWS built into the map and a machine on top. Returns how many were placed.
 */
int catapults_place(CatapultField *field, TileMap *map, uint32_t seed, int first_col, int last_col);

/* One tick; `body` is where he is. */
void catapults_update(CatapultField *field, const TileMap *map, Rect body);

/* Strikes every machine `box` touches; how many broke. */
int catapults_strike(CatapultField *field, Rect box);

Rect catapult_rect(const Catapult *catapult);
Rect catapult_ball_rect(const Catapult *catapult);

/* The ball in the air bursts where it is (a wall, him, his shield): the splash and its events are there, not at the aimed spot. Harmless: no shove from the splash. Nothing when none flies. */
void catapult_ball_burst(Catapult *catapult, bool harmless);

/* Is he in the burst or the ball? (the shove). The index of the catapult, or -1. */
int catapults_touching(const CatapultField *field, Rect body);

/* 0 wound down .. 1 at the end of the swing: the arm's angle in the picture (idle 0, creaking 0..1 as it winds, flinging 1 -> 0). */
float catapult_arm(const Catapult *catapult);

int catapults_count(const CatapultField *field);

#endif /* BERNIE_CATAPULT_H */
