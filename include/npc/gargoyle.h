/*
 * gargoyle.h - The Clocktower's Chime Gargoyle: a stone gargoyle with a dented bell on its back; it strikes the bell and a ring of sound runs along the floor.
 */
#ifndef BERNIE_GARGOYLE_H
#define BERNIE_GARGOYLE_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum GargoyleState {
    GARGOYLE_PERCHED,        /* breathing on its ledge */
    GARGOYLE_REARING,        /* the hammer comes up: the warning */
    GARGOYLE_SLAMMING,       /* the hammer strikes the bell on its back */
    GARGOYLE_RECOVERING,     /* catching its breath */
    GARGOYLE_STAGGERED,      /* the first blow */
    GARGOYLE_FLUNG,          /* struck down */
} GargoyleState;

enum {
    GARGOYLE_EVENT_REAR = 1,    /* the hammer comes up with a low bell tone */
    GARGOYLE_EVENT_SLAM = 2,    /* it has struck the bell: the ring starts */
    GARGOYLE_EVENT_HURT = 4,    /* the first blow */
    GARGOYLE_EVENT_STRUCK = 8,
    GARGOYLE_EVENT_FROZEN = 16,
    GARGOYLE_EVENT_THAWED = 32
};

typedef struct Gargoyle {
    bool active;
    GargoyleState state;
    Body body;
    int facing;
    float timer;            /* seconds in the state */
    float walk_distance;    /* drives the cycle */
    float frozen;           /* seconds left frozen */
    int hits_left;          /* blows still to take */
    float ring;             /* the sound ring's radius (px); 0: none */
    bool ring_stopped;      /* the ring stands still (the watch's): it does not spread and does not touch him */
    Vec2 ring_at;           /* where the ring started: its middle, on the floor it runs along */
    float rest;
    uint8_t events;
} Gargoyle;

typedef struct GargoyleField {
    FlingScreen screen;
    Vec2 stop_at;           /* the watch's ring of stopped time, set by the game rule each tick (radius 0: none) */
    float stop_radius;
    Gargoyle items[MAX_GARGOYLES];
} GargoyleField;

void gargoyles_clear(GargoyleField *field);

/* One gargoyle perched with its feet at `feet`. False when the field is full. */
bool gargoyles_add(GargoyleField *field, Vec2 feet, Facing facing);

/* One tick; a ring of sound that the watch's circle (the field's `stop_at`, `stop_radius`) touches stands still (the gargoyle itself is held by world/game_time_stop.h). */
void gargoyles_update(GargoyleField *field, const TileMap *map, Rect him);

Rect gargoyle_rect(const Gargoyle *gargoyle);

/* A blow over `area`: the first staggers, the last flings (toward `dir`). How many were struck either way. */
int gargoyles_strike(GargoyleField *field, Rect area, int dir);
int gargoyles_freeze(GargoyleField *field, Rect area);
int gargoyles_touching(const GargoyleField *field, Rect body);

/* Is `body` caught by one of the rings (at its wavefront, on its floor and not jumping it)? The ring's middle in `from_x`. */
bool gargoyles_ring_hits(const GargoyleField *field, Rect body, float *from_x);

#endif /* BERNIE_GARGOYLE_H */
