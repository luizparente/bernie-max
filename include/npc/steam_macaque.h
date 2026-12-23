/*
 * steam_macaque.h - The Steam Macaques of the Hot Springs: fluffy snow monkeys with a flushed red face and a folded towel slipping off the head (the user's brief, 2026-12-21).
 *
 * A basic leaper: it SCAMPERS along a ledge, turning at the edges, and every few steps CROUCHES (the warning) and HOPS; now and then it stops and pushes its towel back up.
 * Every blow flings it (fling.h). The art round holds only what a picture needs; the rules come after the art is approved. No SDL.
 */
#ifndef BERNIE_STEAM_MACAQUE_H
#define BERNIE_STEAM_MACAQUE_H

#include <stdbool.h>
#include <stdint.h>
#include <stdint.h>

#include "world/tilemap.h"
#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"

typedef enum SteamMacaqueState {
    MACAQUE_SCAMPERING,
    MACAQUE_CROUCHING,      /* about to hop */
    MACAQUE_HOPPING,
    MACAQUE_LANDING,
    MACAQUE_ADJUSTING,      /* sitting, pushing the towel back up */
    MACAQUE_FLUNG
} SteamMacaqueState;

enum {
    MACAQUE_EVENT_STEP = 1,
    MACAQUE_EVENT_HOP = 2,
    MACAQUE_EVENT_LAND = 4,
    MACAQUE_EVENT_ADJUST = 8,
    MACAQUE_EVENT_STRUCK = 16,
    MACAQUE_EVENT_FROZEN = 32,
    MACAQUE_EVENT_THAWED = 64
};

typedef struct SteamMacaque {
    bool active;
    SteamMacaqueState state;
    Body body;
    int facing;             /* +1 right, -1 left */
    int variant;            /* 0..2: the towel's stripe (blue, red, green), fixed at spawn */
    float walk_distance;    /* px travelled: drives the gait */
    float timer;            /* seconds in this state (flown, when flung) */
    float frozen;
    float next_step;        /* walk_distance at which the next step is heard... */
    float next_hop;         /* ...and at which it hops */
    int hops;
    uint8_t events;         /* MACAQUE_EVENT_* of this tick */
} SteamMacaque;

typedef struct SteamMacaqueField {
    FlingScreen screen;
    SteamMacaque items[MAX_MACAQUES];
} SteamMacaqueField;

void steam_macaques_clear(SteamMacaqueField *field);

/* One with its feet at `feet`. False when the field is full or `field` is NULL. */
bool steam_macaques_add(SteamMacaqueField *field, Vec2 feet, Facing facing, uint32_t seed);

Rect steam_macaque_rect(const SteamMacaque *macaque);

/* Scampering macaques on the flats and decks between `first_col` and `last_col`, from their own stream. Returns how many. */
int steam_macaques_place(SteamMacaqueField *field, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);
void steam_macaques_update(SteamMacaqueField *field, const TileMap *map);
/* A blow in `area` going `dir`; a frozen clock; what is touching him; how many are left. */
int steam_macaques_strike(SteamMacaqueField *field, Rect area, int dir);
int steam_macaques_freeze(SteamMacaqueField *field, Rect area);
int steam_macaques_touching(const SteamMacaqueField *field, Rect body);
int steam_macaques_count(const SteamMacaqueField *field);

#endif /* BERNIE_STEAM_MACAQUE_H */
