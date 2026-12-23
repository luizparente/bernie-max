/*
 * hotsprings.h - What the Hot Springs (stage 15, "hot-springs") holds: the bathhouse valley the Sugar Plum Baron took, where snow gives way to steam. Its own creatures, the game's geysers,
 * steam vents, movers, spikes and falling icicles dressed for the springs, the pools and fog banks, the furniture, and the fan's gust. The captives are the game's villagers.
 * (`spring.h` and game_update_springs are the spring PADS: everything of this stage is "hotsprings".)
 */
#ifndef BERNIE_HOTSPRINGS_H
#define BERNIE_HOTSPRINGS_H

#include <stdbool.h>
#include <stdint.h>

#include "npc/geyser_toad.h"
#include "npc/kettle_wisp.h"
#include "npc/steam_macaque.h"
#include "world/geyser.h"
#include "world/hot_pools.h"
#include "world/hot_props.h"
#include "world/icicle.h"
#include "world/mover.h"
#include "world/spikes.h"
#include "world/steam.h"
#include "world/valve.h"

/* The fan's gust: where it left the fan, which way, how long ago. */
typedef struct FanGust {
    bool active;
    bool charged;           /* held for FAN_CHARGE_TIME: wide, across the whole screen */
    Vec2 pos;
    int dir;
    float age;
    bool striking;          /* the one tick in which it bites (game_fan.h) */
} FanGust;

/* Where the parts of the stage stand, in columns (all 0 outside the Hot Springs). */
typedef struct HotLayout {
    int terraces_first;     /* the Bathhouse Terraces (the Snowy Trail is what comes before)... */
    int geysers_first;      /* ...the Geyser Field... */
    int cave_door_col;      /* ...the steam curtain over the mouth of the cave spring... */
    int cave_first;         /* ...the monkeys' chamber... */
    int cave_last;
    int room_first;         /* ...and the sealed coin room behind it (the pipes lead there and back)... */
    int room_last;
    int cliffs_first;       /* ...the Misty Cliffs Run... */
    int exit_first;         /* ...and the lookout */
    int splash_col;         /* the pool below the lookout, three columns, where the freed monkeys splash when he gets there */
} HotLayout;

/* A thing in the way that gets out of it: the steam curtain over the cave (the fan blows it apart) and the bamboo gate (its lever draws it up into the rock). */
typedef struct HotBarrier {
    bool present;
    bool open;
    float time;             /* seconds since it began to open */
    int col, top_row, bottom_row;
} HotBarrier;

#define HOT_VENT_GROUP 0    /* the levers' groups: the vents a lever calms ("redirects the water")... */
#define HOT_GATE_GROUP 1    /* ...and the one that opens the gate */

enum {
    HOT_EVENT_GUST = 1,
    HOT_EVENT_GUST_WIDE = 2,
    HOT_EVENT_CURTAIN = 4,      /* the steam curtain is blown apart */
    HOT_EVENT_GATE = 8,
    HOT_EVENT_BUN = 16,
    HOT_EVENT_CHARM = 32,
    HOT_EVENT_GLIDE = 64        /* the fan has just opened over his head */
};

typedef struct Hotsprings {
    bool present;
    HotLayout layout;
    HotBarrier curtain, gate;
    ValveField levers;
    float fog_clear[MAX_HOT_FOGS];      /* seconds each bank stays blown away */
    bool was_gliding;
    uint8_t events;                     /* HOT_EVENT_* of this tick */
    SteamMacaqueField macaques;
    KettleWispField wisps;
    GeyserToadField toads;
    GeyserField geysers;    /* the geyser field's timed jets */
    SteamField vents;       /* the hot-vent grates */
    MoverField movers;      /* floating logs (CATWALK), rafts (LIFT), geyser-lifted decks (PISTON) */
    SpikeField spikes;      /* rows of volcanic rock */
    IcicleField drips;      /* the snowmelt that falls in rhythm */
    HotPoolField pools;
    HotPropField props;
    FanGust gust;
} Hotsprings;

#endif /* BERNIE_HOTSPRINGS_H */
