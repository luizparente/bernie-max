/*
 * cuckoo.h - The Clocktower's Cuckoo Sentry: a carved wooden cuckoo that bursts from a little clock door in the wall, dives and goes home.
 */
#ifndef BERNIE_CUCKOO_H
#define BERNIE_CUCKOO_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/tilemap.h"
#include "world/physics.h"

typedef enum CuckooState {
    CUCKOO_HOUSED,           /* behind its shut door */
    CUCKOO_CALLING,          /* the door flaps and chimes: the warning */
    CUCKOO_LAUNCHING,        /* thrown out on its spring */
    CUCKOO_DIVING,           /* the arc */
    CUCKOO_RETURNING,        /* flying home */
    CUCKOO_PERCHED,          /* on the sill, clacking */
    CUCKOO_FLUNG,            /* struck */
} CuckooState;

enum {
    CUCKOO_EVENT_CHIME = 1,     /* its door flaps open with a chime: the warning */
    CUCKOO_EVENT_LAUNCH = 2,    /* thrown out on its spring */
    CUCKOO_EVENT_CLACK = 4,     /* its wings clack like castanets */
    CUCKOO_EVENT_SHUT = 8,      /* the door has shut behind it */
    CUCKOO_EVENT_STRUCK = 16,
    CUCKOO_EVENT_FROZEN = 32,
    CUCKOO_EVENT_THAWED = 64
};

typedef struct Cuckoo {
    bool active;            /* the bird: false once a struck one has left the screen */
    bool clock;             /* its clock house hangs here, on its post, for good: it outlives the bird */
    CuckooState state;
    Body body;
    int facing;
    float timer;            /* seconds in the state */
    float walk_distance;    /* drives the cycle */
    float frozen;           /* seconds left frozen */
    Vec2 door;             /* the bottom middle of its clock door (px) */
    Vec2 from;             /* where the dive began... */
    Vec2 target;           /* ...and where he was: the bottom of the arc (its middle) */
    float rest;            /* seconds its door stays shut */
    float next_clack;
    uint8_t events;
} Cuckoo;

typedef struct CuckooField {
    FlingScreen screen;
    Cuckoo items[MAX_CUCKOOS];
} CuckooField;

void cuckoos_clear(CuckooField *field);

/* One cuckoo housed in the door whose bottom middle is `door`. False when the field is full. */
bool cuckoos_add(CuckooField *field, Vec2 door, Facing facing);

void cuckoos_update(CuckooField *field, Rect him);

/* Is it out of its door (and so can be struck)? */
bool cuckoo_is_out(const Cuckoo *cuckoo);

Rect cuckoo_rect(const Cuckoo *cuckoo);

/* A blow over `area`: every cuckoo out of its door and in it is flung toward `dir`. How many. */
int cuckoos_strike(CuckooField *field, Rect area, int dir);
int cuckoos_freeze(CuckooField *field, Rect area);
int cuckoos_touching(const CuckooField *field, Rect body);

/* Where the wooden post under this clock stands: the top of the first tile (solid, or a plank) below the middle of its door; the map's foot when there is none. */
float cuckoo_post_foot(const Cuckoo *cuckoo, const TileMap *map);

#endif /* BERNIE_CUCKOO_H */
