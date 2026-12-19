/*
 * golem.h - The Stone Golems of Abandoned Mine.
 *
 * Tough and slow: a hulking figure of dark rock with glowing gold cracks, that plods about the place it stood (GOLEM_PATROL_RADIUS_PX), and every GOLEM_WALK_TIME seconds stops, raises both fists and SLAMS
 * the ground: a short shockwave runs along the floor GOLEM_SHOCK_REACH_PX each way (GOLEM_SLAM_TIME), which shoves him if he is on the ground within it. Before each slam its cracks PULSE brighter for
 * GOLEM_PULSE_TIME: the pulse is the warning, and it marks the WEAK POINT: a blow that lands while the cracks pulse counts (GOLEM_HITS of them and it is flung off, the whole rock of it, on the penguin's arc);
 * at any other time a blow only rings off the stone (a `CLINK` event, no harm done to it). Touching it as it walks shoves him like a penguin. The Icy Sword freezes it. `golem_pose` is the one answer
 * to how it looks. No SDL.
 */
#ifndef BERNIE_GOLEM_H
#define BERNIE_GOLEM_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum GolemState {
    GOLEM_WALKING,
    GOLEM_PULSING,          /* the wind-up: fists raised, cracks bright: the weak point */
    GOLEM_SLAMMING,         /* the fists are down and the wave runs */
    GOLEM_RECOVERING,       /* it straightens up */
    GOLEM_FLUNG             /* the last blow: thrown at once, off the screen */
} GolemState;

enum {
    GOLEM_EVENT_STEP = 1,       /* a heavy step */
    GOLEM_EVENT_PULSE = 2,      /* the cracks begin to pulse (a low hum) */
    GOLEM_EVENT_SLAM = 4,       /* the fists hit the floor */
    GOLEM_EVENT_HIT = 8,        /* a blow landed on the weak point (not the last) */
    GOLEM_EVENT_CLINK = 16,     /* a blow rang off the stone */
    GOLEM_EVENT_STRUCK = 32,    /* the last blow: it is flung */
    GOLEM_EVENT_FROZEN = 64,
    GOLEM_EVENT_THAWED = 128
};

typedef struct Golem {
    bool active;
    GolemState state;
    Body body;
    int facing;
    float home_x;
    float walk_distance;
    float next_step;
    float timer;            /* seconds in the state (walking: since the last slam) */
    int hits;               /* weak-point blows taken so far */
    float hurt;             /* seconds of flinch left after a hit */
    float frozen;
    uint8_t events;
} Golem;

typedef struct GolemField {
    FlingScreen screen;
    Golem items[MAX_GOLEMS];
} GolemField;

typedef struct GolemPose {
    float glow;             /* 0..1 how bright the cracks burn: a slow breath walking, a full pulse winding up */
    float raise;            /* 0 arms down .. 1 fists high (the wind-up), -1 fists at the floor (the slam) */
    float stride;           /* -1..1: the plod, one beat a step */
    float flinch;           /* 0..1 after a hit */
    float frozen;
    bool flung;
} GolemPose;

void golems_clear(GolemField *golems);

bool golems_add(GolemField *golems, Vec2 feet, Facing facing);

/* Stands them on flat ground four tiles wide with open air over it along `first_col`..`last_col`, GOLEM_GAP_MIN..MAX apart (times `gap_percent`/100), closing up (enemy_ramp.h). Does not clear. */
int golems_place(GolemField *golems, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent, int level_first, int level_last);

void golems_update(GolemField *golems, const TileMap *map);

Rect golem_rect(const Golem *golem);

/* The strip along the floor the shockwave covers right now (a golem slamming), as a box; false when it is not slamming. */
bool golem_shock_rect(const Golem *golem, Rect *box);

/* Is its weak point showing (the cracks pulsing)? */
bool golem_is_weak(const Golem *golem);

/* A blow in `area`, tossed toward `dir`: counts only while the cracks pulse; the last one flings it. How many golems it touched (clinks included). */
int golems_strike(GolemField *golems, Rect area, int dir);

int golems_freeze(GolemField *golems, Rect area);

/* The golem (not flung, not frozen) touching `body`, or -1. */
int golems_touching(const GolemField *golems, Rect body);

/* The golem whose shockwave is under `body` (it stands on the ground within it), or -1. */
int golems_shocking(const GolemField *golems, Rect body);

int golems_count(const GolemField *golems);

GolemPose golem_pose(const Golem *golem);

#endif /* BERNIE_GOLEM_H */
