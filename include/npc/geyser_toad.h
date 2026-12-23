/*
 * geyser_toad.h - The Geyser Toads of the Hot Springs: massive warty toads half sunk in a hot pool, a mossy toadstool on their back (the user's brief, 2026-12-21).
 *
 * A tough spitter: it sits and breathes, swells its throat for TOAD_INFLATE_TIME (the warning), SPITS a high arc of scalding water that lands in a splash, and sometimes HOPS to
 * another pool. Its "feet" are the waterline it sits in. The art round holds only what a picture needs; the rules come after the art is approved. No SDL.
 */
#ifndef BERNIE_GEYSER_TOAD_H
#define BERNIE_GEYSER_TOAD_H

#include <stdbool.h>
#include <stdint.h>
#include <stdint.h>

#include "world/tilemap.h"
#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"

typedef enum GeyserToadState {
    TOAD_SITTING,
    TOAD_INFLATING,
    TOAD_SPITTING,
    TOAD_HOPPING,
    TOAD_STRUCK,            /* reeling from a blow that did not fling it */
    TOAD_FLUNG
} GeyserToadState;

enum {
    TOAD_EVENT_GURGLE = 1,
    TOAD_EVENT_SPIT = 2,
    TOAD_EVENT_HOP = 4,
    TOAD_EVENT_LAND = 8,
    TOAD_EVENT_HURT = 16,
    TOAD_EVENT_STRUCK = 32,
    TOAD_EVENT_FROZEN = 64,
    TOAD_EVENT_THAWED = 128
};

typedef struct GeyserToad {
    bool active;
    GeyserToadState state;
    Body body;
    int facing;             /* +1 right, -1 left */
    int variant;            /* fixed at spawn */
    float walk_distance;    /* px travelled: drives the gait */
    float timer;            /* seconds in this state (flown, when flung) */
    float frozen;
    float spot_x[2];        /* the two places it hops between (its middle)... */
    int spot;               /* ...which it is on, or hopping to */
    float floor_y;          /* what its underside rests on */
    float cooldown;
    int spits;              /* since the last hop */
    int blows;              /* taken */
    uint16_t events;        /* TOAD_EVENT_* of this tick */
} GeyserToad;

/* A glob of scalding water in the air, and the splash where one has landed. */
typedef struct ToadGlob {
    bool active;
    Vec2 pos;
    Vec2 vel;
    float floor_y;          /* the height it was aimed at: where it splashes on the way down */
} ToadGlob;

typedef struct ToadSplash {
    bool active;
    Vec2 at;                /* where it met the floor */
    float age;              /* seconds since */
} ToadSplash;

typedef struct GeyserToadField {
    FlingScreen screen;
    GeyserToad items[MAX_TOADS];
    ToadGlob globs[MAX_TOAD_GLOBS];
    ToadSplash splashes[MAX_TOAD_GLOBS];
} GeyserToadField;

void geyser_toads_clear(GeyserToadField *field);

/* One with its feet at `feet`. False when the field is full or `field` is NULL. */
bool geyser_toads_add(GeyserToadField *field, Vec2 feet, Facing facing, uint32_t seed);

Rect geyser_toad_rect(const GeyserToad *toad);

void geyser_toads_update(GeyserToadField *field, const TileMap *map, Rect him);
/* The index of a splash or a glob in the air that touches `body`, or -1 (both count as scalding water). */
bool geyser_toads_scalding(const GeyserToadField *field, Rect body, float *from_x);
/* A blow in `area` going `dir`; a frozen clock; what is touching him; how many are left. */
int geyser_toads_strike(GeyserToadField *field, Rect area, int dir);
int geyser_toads_freeze(GeyserToadField *field, Rect area);
int geyser_toads_touching(const GeyserToadField *field, Rect body);
int geyser_toads_count(const GeyserToadField *field);

#endif /* BERNIE_GEYSER_TOAD_H */
