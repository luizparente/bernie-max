/*
 * villager.h - The gingerbread folk of Gingerbread Village, frozen in icing by the Sugar Plum Baron.
 *
 * VILLAGER_COUNT of them stand in a block of icing along each village (a flat stretch of street or rooftop, spread over the level). Only the Peppermint Pop Cannon's
 * charged SWIRL frees one (`villagers_swirl`): the icing cracks for VILLAGER_CRACK_TIME, bursts, and the little gingerbread person is free and hops for joy from then on
 * (every VILLAGER_CHEER_GAP). They are scenery that matters: nothing shoves him or can hurt them, and he walks through them. When the last one is free the game rains
 * coins (game_villagers.h); a village's villagers are a few steps off the main road, so freeing them takes the cannon from the underpass.
 * `villager_pose` says how one looks now (its state, how far the icing has cracked, its hop): the painter and the effects read that one answer. No SDL.
 */
#ifndef BERNIE_VILLAGER_H
#define BERNIE_VILLAGER_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/tilemap.h"

typedef enum VillagerState {
    VILLAGER_ICED,          /* in the icing */
    VILLAGER_CRACKING,      /* the swirl has hit: the icing is breaking */
    VILLAGER_FREE
} VillagerState;

/* What happened in the last tick (bits of Villager.events). */
enum {
    VILLAGER_EVENT_CRACK = 1,   /* the swirl hit it */
    VILLAGER_EVENT_FREED = 2,   /* the icing burst */
    VILLAGER_EVENT_CHEER = 4    /* a hop for joy */
};

typedef struct Villager {
    bool active;
    VillagerState state;
    Vec2 feet;              /* bottom middle */
    int variant;            /* 0 .. VILLAGER_VARIANTS - 1: the scarf */
    float timer;            /* seconds in the state; free: since the last cheer */
    uint8_t events;
    bool barney;            /* it is Barney who is shut in here (world/game_barney.h): he runs off with Bernie, and does not stay to hop */
} Villager;

typedef struct VillagerField {
    Villager items[MAX_VILLAGERS];
    bool rewarded;          /* the shower of coins has fallen */
    bool reward_event;      /* ...in this very tick: the last one has just been freed (for the effects and the sound) */
} VillagerField;

typedef struct VillagerPose {
    VillagerState state;
    float crack;            /* 0 .. 1: how far the icing has cracked */
    float hop;              /* px up from the ground (a cheer) */
    int variant;
} VillagerPose;

void villagers_clear(VillagerField *villagers);

/* Stands one in its icing with its feet at `feet`. False when the field is full. */
bool villagers_add(VillagerField *villagers, Vec2 feet, int variant);

/*
 * `count` villagers on flat ground three wide with VILLAGER_AIR_ROWS of open air over it in columns `first_col`..`last_col`: the range is cut into `count` equal parts
 * and each gets one, from its middle outwards. From `seed` (a stream of its own). Returns how many found a place.
 */
int villagers_place(VillagerField *villagers, const TileMap *map, uint32_t seed, int first_col, int last_col, int count);

void villagers_update(VillagerField *villagers);

Rect villager_rect(const Villager *villager);

/* The swirl over `area` cracks every iced villager it overlaps; how many. */
int villagers_swirl(VillagerField *villagers, Rect area);

int villagers_count(const VillagerField *villagers);
int villagers_freed(const VillagerField *villagers);      /* those cracking or free */

/* Are there any, and are they all free? (Cracking counts: the last swirl has hit.) */
bool villagers_all_freed(const VillagerField *villagers);

VillagerPose villager_pose(const Villager *villager);

#endif /* BERNIE_VILLAGER_H */
