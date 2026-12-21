/*
 * kite_scout.h - The Kite Scouts of the Snow Fort: the flyers.
 *
 * A tiny snow soldier in a red scarf hanging under a patched cloth kite, riding the air above the fort. It glides in a smooth sweep (KITE_SWEEP_PX either side of its place, KITE_SPEED, a gentle bob), the
 * kite's tail ribbons streaming behind it, and now and then, when he is under it within KITE_DROP_REACH_PX, it stops and ROCKS for KITE_ROCK_TIME (the telegraph: the kite tips and the pouch at its belt swings)
 * and drops a snowball bomb. The bomb falls (a fuse sparking), and bursts into a puff of snow on the ground, on him, or on anything solid; it hurts only while it is falling and in the instant it bursts
 * (`kite_bombs_touching`), never in the puff. A touch of the scout shoves him like a gull. Every blow FLINGS it (fling.h) and the Icy Sword freezes it where it hangs. Placed over the floor
 * (kite_scouts_place), mostly along the battlements. `kite_pose` says how it looks now; the painter and the effects draw from that one answer. No SDL.
 */
#ifndef BERNIE_KITE_SCOUT_H
#define BERNIE_KITE_SCOUT_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum KiteState {
    KITE_GLIDING,           /* the sweep */
    KITE_ROCKING,           /* stopped, rocking: the bomb is about to drop */
    KITE_FLUNG              /* struck: thrown at once, through everything and out of the screen */
} KiteState;

/* What happened in the last tick (bits of KiteScout.events), for the effects and the sounds. */
enum {
    KITE_EVENT_FLAP = 1,        /* the cloth snaps at the end of a sweep */
    KITE_EVENT_ROCK = 2,        /* it has begun to rock: the kite's frame creaks */
    KITE_EVENT_DROP = 4,        /* the bomb leaves the pouch */
    KITE_EVENT_STRUCK = 8,      /* flung by a blow */
    KITE_EVENT_FROZEN = 16,     /* the Icy Sword has just frozen it */
    KITE_EVENT_THAWED = 32      /* it is let go */
};

typedef struct KiteScout {
    bool active;
    KiteState state;
    Body body;
    int facing;             /* -1 or +1: the way it is gliding (the tail streams the other way) */
    int variant;            /* the patches of the kite: fixed at spawn */
    float home_x;           /* the middle of its sweep */
    float home_y;           /* the top of its box at the middle of the bob */
    float phase;            /* radians into the sweep */
    float timer;            /* seconds rocking, or flown (flung) */
    float drop_in;          /* seconds until it may drop the next bomb */
    uint32_t rng;           /* its own stream: the next gap */
    float frozen;           /* seconds of ice left (freeze.h) */
    uint8_t events;
} KiteScout;

typedef struct KiteBomb {
    bool active;
    bool burst;             /* it has burst: the puff of snow (harmless) */
    Vec2 pos;               /* top-left */
    Vec2 vel;
    float timer;            /* seconds since it left the pouch, or since it burst */
    uint8_t events;
} KiteBomb;

enum {
    KITE_BOMB_EVENT_BURST = 1   /* it has just burst: the puff and its sound */
};

typedef struct KiteScoutField {
    FlingScreen screen;
    KiteScout items[MAX_KITE_SCOUTS];
    KiteBomb bombs[MAX_KITE_BOMBS];
} KiteScoutField;

typedef struct KitePose {
    float glide;            /* the flutter's phase, radians */
    float rock;             /* -1 .. +1: the kite's tilt while rocking (0 when gliding) */
    float pouch;            /* 0 .. 1: how far the pouch swings out before the drop */
    float frozen;           /* 0 not frozen .. 1 just frozen */
} KitePose;

void kite_scouts_clear(KiteScoutField *field);

/* Puts one with its sweep centred over `feet_x` and its box riding KITE_ALTITUDE_PX over `floor_y`, its look and timing rolled from `seed`. False when the field is full. */
bool kite_scouts_add(KiteScoutField *field, float feet_x, float floor_y, uint32_t seed);

/* Scouts over the floor in columns `first_col`..`last_col`: KITE_GAP_MIN_COLS to KITE_GAP_MAX_COLS apart (times `gap_percent`/100), over firm floor with KITE_AIR_ROWS of open air over it. Returns how many. */
int kite_scouts_place(KiteScoutField *field, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);

/* One tick; `him` is his body (it drops bombs when he is under it). */
void kite_scouts_update(KiteScoutField *field, const TileMap *map, Rect him);

Rect kite_scout_rect(const KiteScout *scout);

int kite_scouts_strike(KiteScoutField *field, Rect area, int dir);
int kite_scouts_freeze(KiteScoutField *field, Rect area);

/* The unfrozen scout touching `body` (the first), or -1. */
int kite_scouts_touching(const KiteScoutField *field, Rect body);

/* The falling bomb that touches `body` (it bursts there), or -1. */
int kite_bombs_touching(KiteScoutField *field, Rect body);

/* The bomb's box. */
Rect kite_bomb_rect(const KiteBomb *bomb);

int kite_scouts_count(const KiteScoutField *field);

KitePose kite_pose(const KiteScout *scout);

#endif /* BERNIE_KITE_SCOUT_H */
