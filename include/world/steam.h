/*
 * steam.[ch] - The Elf Workshop's steam vents.
 *
 * A vent in the floor runs on a clock (STEAM_PERIOD) with a phase of its own, fixed at spawn: it rests, then HISSES for STEAM_HISS_TIME (white puffs, the warning: a cuckoo
 * clock on the wall beside some of them pops its bird as it begins), then BURSTS for STEAM_BURST_TIME: a jet STEAM_JET_ROWS tall that shoves him if he is in it. A turned valve
 * (valve.h) shuts every vent of its group for VALVE_SHUT_TIME: a shut vent only breathes a thin wisp. No SDL.
 */
#ifndef BERNIE_STEAM_H
#define BERNIE_STEAM_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/tilemap.h"

typedef enum SteamState {
    STEAM_REST,
    STEAM_HISS,
    STEAM_BURST,
    STEAM_SHUT          /* a valve has closed it */
} SteamState;

enum {
    STEAM_EVENT_HISS = 1,       /* the warning has begun */
    STEAM_EVENT_BURST = 2,      /* the jet has begun */
    STEAM_EVENT_END = 4         /* the jet has ended */
};

typedef struct Steam {
    bool active;
    Vec2 base;          /* where the nozzle meets the floor: x is its middle */
    float phase;        /* seconds into the cycle (it advances) */
    int group;          /* the valve that shuts it, or -1 */
    bool clock;         /* a cuckoo clock hangs on the wall beside it */
    float shut;         /* seconds of valve left; 0 = open */
    uint8_t events;
} Steam;

typedef struct SteamField {
    Steam items[MAX_STEAMS];
} SteamField;

void steams_clear(SteamField *steams);

/* Puts a vent with its nozzle at `base`, starting `phase` seconds into its cycle. False when full. */
bool steams_add(SteamField *steams, Vec2 base, float phase, bool clock);

/* Vents on flat floor with open air over it in columns `first_col`..`last_col`, STEAM_GAP_MIN_COLS to STEAM_GAP_MAX_COLS apart (times `gap_percent`/100); from `seed`; adds to what is there (a stage calls it once for each part of the level). Returns how many. */
int steams_place(SteamField *steams, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);

/* One tick. */
void steams_update(SteamField *steams);

SteamState steam_state(const Steam *steam);

/* The jet's box while it bursts (a zero-size rect at the nozzle otherwise). */
Rect steam_jet_rect(const Steam *steam);

/* The vent whose jet is bursting and touches `body`, or -1. */
int steams_touching(const SteamField *steams, Rect body);

/* Shuts every vent of `group` for VALVE_SHUT_TIME; how many. */
int steams_shut(SteamField *steams, int group);

int steams_count(const SteamField *steams);

#endif /* BERNIE_STEAM_H */
