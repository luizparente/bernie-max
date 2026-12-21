/*
 * piranha.h - The Icefang Piranhas of Arctic Falls: the water's ambush.
 *
 * A fish with a jaw of icicle teeth that lives in the gaps of the rapids and waits UNDER the water. When he comes within PIRANHA_REACH_PX of it (across the water, and not far above it) a RIPPLE and a shadow
 * show where it is for PIRANHA_RIPPLE_TIME (plus its place in a group: two or three of them go PIRANHA_STAGGER_TIME apart), then it LEAPS out in a high arc (PIRANHA_LEAP_SPEED, a drift toward him),
 * falls back with a SPLASH and rests PIRANHA_REST_TIME under the water. Only a leaping one can be touched, struck or frozen; touching one shoves him like a penguin; a blow FLINGS it (fling.h). No SDL.
 */
#ifndef BERNIE_PIRANHA_H
#define BERNIE_PIRANHA_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/falls_gap.h"
#include "world/physics.h"

typedef enum PiranhaState {
    PIRANHA_LURKING,        /* under the water, waiting */
    PIRANHA_RIPPLING,       /* the ripple and the shadow: it is about to leap */
    PIRANHA_LEAPING,
    PIRANHA_RESTING,        /* back under the water */
    PIRANHA_FLUNG
} PiranhaState;

enum {
    PIRANHA_EVENT_RIPPLE = 1,       /* the ripple has begun */
    PIRANHA_EVENT_LEAP = 2,         /* it has burst out of the water */
    PIRANHA_EVENT_SPLASH = 4,       /* it has dropped back in */
    PIRANHA_EVENT_STRUCK = 8,
    PIRANHA_EVENT_FROZEN = 16,
    PIRANHA_EVENT_THAWED = 32
};

typedef struct Piranha {
    bool active;
    PiranhaState state;
    Body body;
    int facing;
    float home_x;           /* its place in the water (the middle) */
    float water_y;          /* the surface it leaps from */
    float delay;            /* seconds added to its ripple: its place in a group */
    float timer;
    float frozen;
    uint8_t events;
} Piranha;

typedef struct PiranhaField {
    FlingScreen screen;
    Piranha items[MAX_PIRANHAS];
} PiranhaField;

typedef struct PiranhaPose {
    float ripple;           /* 0 .. 1 over the ripple (the shadow grows) */
    float arc;              /* -1 rising .. +1 falling (the nose follows the arc) */
    float frozen;
} PiranhaPose;

void piranhas_clear(PiranhaField *piranhas);

/* One lurking in the water at `x` whose surface is at `water_y`, going `delay` seconds after the first of its group. False when full. */
bool piranhas_add(PiranhaField *piranhas, float x, float water_y, float delay);

/* A group of one to PIRANHA_GROUP_MAX in every gap of the rapids (`gaps`, `count`), from `seed`'s own stream. How many. */
int piranhas_place(PiranhaField *piranhas, const FallsGap *gaps, int count, float water_y, uint32_t seed);

void piranhas_update(PiranhaField *piranhas, Rect him);

Rect piranha_rect(const Piranha *piranha);
int piranhas_strike(PiranhaField *piranhas, Rect area, int dir);
int piranhas_freeze(PiranhaField *piranhas, Rect area);

/* The leaping, unfrozen piranha touching `body` (the first), or -1. */
int piranhas_touching(const PiranhaField *piranhas, Rect body);
int piranhas_count(const PiranhaField *piranhas);
PiranhaPose piranha_pose(const Piranha *piranha);

#endif /* BERNIE_PIRANHA_H */
