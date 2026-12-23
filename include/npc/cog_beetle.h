/*
 * cog_beetle.h - The Clocktower's Cog Beetle: a brass beetle whose shell is a turning cogwheel; it crawls, turns at ledges and rides gears round their rims.
 */
#ifndef BERNIE_COG_BEETLE_H
#define BERNIE_COG_BEETLE_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/clock_machines.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum CogBeetleState {
    BEETLE_CRAWLING,         /* walking its ledge */
    BEETLE_RIDING,           /* carried round a gear rim */
    BEETLE_IDLING,           /* a tick and a fidget */
    BEETLE_REARING,          /* the warning */
    BEETLE_NIPPING,          /* the nip */
    BEETLE_FLUNG,            /* struck */
} CogBeetleState;

/* What happened to a beetle in the last tick (bits). */
enum {
    BEETLE_EVENT_TICK = 1,      /* its clockwork has ticked as it walked */
    BEETLE_EVENT_REAR = 2,
    BEETLE_EVENT_NIP = 4,
    BEETLE_EVENT_STRUCK = 8,
    BEETLE_EVENT_FROZEN = 16,
    BEETLE_EVENT_THAWED = 32
};

typedef struct CogBeetle {
    bool active;
    CogBeetleState state;
    Body body;
    int facing;
    float timer;            /* seconds in the state */
    float walk_distance;    /* drives the cycle */
    float frozen;           /* seconds left frozen */
    int variant;            /* 0 .. COG_BEETLE_VARIANTS - 1: its shell, fixed at spawn */
    bool carried;           /* it lives on a platform of the works (a gear's ledge, a rail's deck)... */
    int machine;            /* ...this one... */
    float along;            /* ...this far from its left end (px, its own middle) */
    float next_tick;        /* the walk distance of its next tick */
    float walked;           /* seconds walked since it last stopped */
    float rest;             /* seconds before it can rear again */
    uint8_t events;
} CogBeetle;

typedef struct CogBeetleField {
    FlingScreen screen;
    CogBeetle items[MAX_COG_BEETLES];
} CogBeetleField;

void cog_beetles_clear(CogBeetleField *field);

/* One beetle standing with its feet at `feet`. False when the field is full. */
bool cog_beetles_add(CogBeetleField *field, Vec2 feet, Facing facing, int variant);

/* One beetle riding the platform of `machines->items[machine]` (its first foothold). False when the field is full or there is nothing to stand on there. */
bool cog_beetles_add_on(CogBeetleField *field, const ClockMachineField *machines, int machine, int variant);

void cog_beetles_update(CogBeetleField *field, const TileMap *map, const ClockMachineField *machines, Rect him);

/* A blow over `area`: every beetle in it is flung toward `dir`. How many. */
int cog_beetles_strike(CogBeetleField *field, Rect area, int dir);
int cog_beetles_freeze(CogBeetleField *field, Rect area);

/* The unfrozen beetle touching `body` (its nip reaches further), or -1. */
int cog_beetles_touching(const CogBeetleField *field, Rect body);

#endif /* BERNIE_COG_BEETLE_H */
