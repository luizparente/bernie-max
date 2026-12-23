/*
 * kettle_wisp.h - The Kettle Wisps of the Hot Springs: fussy old iron tea kettles that float on their own steam (the user's brief, 2026-12-21).
 *
 * A flyer: it DRIFTS over the pools, stops and WHISTLES for WISP_WHISTLE_TIME with its lid rattling (the warning), then BURSTS a cone of steam from its spout.
 * Every blow flings it (fling.h). The art round holds only what a picture needs; the rules come after the art is approved. No SDL.
 */
#ifndef BERNIE_KETTLE_WISP_H
#define BERNIE_KETTLE_WISP_H

#include <stdbool.h>
#include <stdint.h>
#include <stdint.h>

#include "world/tilemap.h"
#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"

typedef enum KettleWispState {
    WISP_DRIFTING,
    WISP_WHISTLING,
    WISP_BURSTING,
    WISP_FLUNG
} KettleWispState;

enum {
    WISP_EVENT_WHISTLE = 1,
    WISP_EVENT_BURST = 2,
    WISP_EVENT_STRUCK = 4,
    WISP_EVENT_FROZEN = 8,
    WISP_EVENT_THAWED = 16
};

typedef struct KettleWisp {
    bool active;
    KettleWispState state;
    Body body;
    int facing;             /* +1 right, -1 left */
    int variant;            /* fixed at spawn */
    float walk_distance;    /* px travelled: drives the gait */
    float timer;            /* seconds in this state (flown, when flung) */
    float frozen;
    Vec2 home;              /* where it drifts about */
    float cooldown;         /* until it may whistle again */
    float bob;              /* seconds: its rise and fall */
    uint8_t events;         /* WISP_EVENT_* of this tick */
} KettleWisp;

typedef struct KettleWispField {
    FlingScreen screen;
    KettleWisp items[MAX_WISPS];
} KettleWispField;

void kettle_wisps_clear(KettleWispField *field);

/* One with its feet at `feet`. False when the field is full or `field` is NULL. */
bool kettle_wisps_add(KettleWispField *field, Vec2 feet, Facing facing, uint32_t seed);

Rect kettle_wisp_rect(const KettleWisp *wisp);

int kettle_wisps_place(KettleWispField *field, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);
void kettle_wisps_update(KettleWispField *field, Rect him);
/* The cone of steam of a bursting wisp (w 0 when it is not). */
Rect kettle_wisp_cone(const KettleWisp *wisp);
/* A blow in `area` going `dir`; a frozen clock; what is touching him; how many are left. */
int kettle_wisps_strike(KettleWispField *field, Rect area, int dir);
int kettle_wisps_freeze(KettleWispField *field, Rect area);
int kettle_wisps_touching(const KettleWispField *field, Rect body);
int kettle_wisps_count(const KettleWispField *field);

#endif /* BERNIE_KETTLE_WISP_H */
