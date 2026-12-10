/*
 * burrower.h - The worms that lie in the floor of the cave and burst out at him.
 *
 * A burrower is a spot on flat floor with a worm under it. While he is out of its reach it is armed. The moment he
 * walks into its reach (on the floor, BURROWER_REACH_PX to either side) an armed one rolls BURROWER_AMBUSH_PERCENT:
 * on a hit the soil trembles, then the upper body of a worm bursts out of the ground (only BURROWER_RISE_PX of it),
 * lunges toward him with its jaws open, and goes back in; on a miss it stays hidden. Either way it is disarmed until he
 * has walked out of its reach again, so one visit is one roll. A blow (fist, boomerang, fireball) while it is out
 * makes it recoil into the ground at once. While it is out it shoves him like a penguin does (game_burrowers.h).
 * No SDL: `burrower_pose` is the one answer for the painter and the effects.
 */
#ifndef BERNIE_BURROWER_H
#define BERNIE_BURROWER_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/rng.h"
#include "core/tuning.h"
#include "npc/penguin.h"
#include "npc/worm_colour.h"
#include "world/tilemap.h"

typedef enum BurrowerPhase {
    BURROWER_HIDDEN,        /* under the floor, quiet */
    BURROWER_TREMBLE,       /* the soil shivers and crumbles: a warning */
    BURROWER_RISE,          /* bursting out */
    BURROWER_GRAB,          /* out, lunging toward him with its jaws open */
    BURROWER_RETREAT        /* sinking back in */
} BurrowerPhase;

enum {
    BURROWER_EVENT_TREMBLE = 1,     /* the warning begins */
    BURROWER_EVENT_BURST = 2,       /* it breaks the surface: dirt flies */
    BURROWER_EVENT_SNAP = 4,        /* the jaws close */
    BURROWER_EVENT_STRUCK = 8,      /* a blow made it recoil */
    BURROWER_EVENT_FROZEN = 16,     /* the Icy Sword froze it where it stands */
    BURROWER_EVENT_THAWED = 32
};

typedef struct Burrower {
    bool active;
    WormColour colour;      /* rolled once when it is made, and kept */
    Vec2 spot;              /* where it comes out: x its middle, y the floor's surface */
    BurrowerPhase phase;
    float time;             /* seconds into the phase */
    bool armed;             /* it may roll when he comes into reach */
    bool in_reach;          /* he was in reach last tick */
    int facing;             /* -1 or +1: toward him, when it came out */
    bool snapped;           /* this grab has closed its jaws */
    float frozen;           /* seconds of ice left (freeze.h) */
    uint8_t events;
    Rng rng;
} Burrower;

typedef struct BurrowerField {
    Burrower items[MAX_BURROWERS];
} BurrowerField;

typedef struct BurrowerPose {
    float out;              /* how much of it is above the floor, px */
    float lean;             /* how far it leans toward him, px at the head */
    bool jaws_open;
    float shake;            /* trembling soil: 0 .. 1 */
} BurrowerPose;

void burrowers_clear(BurrowerField *burrowers);

/* Puts one in the floor at `spot` (tests and the placer); `seed` makes its rolls its own. False when full. */
bool burrowers_add(BurrowerField *burrowers, Vec2 spot, uint32_t seed);

/*
 * Spots on flat floor of `map` between `first_col` and `last_col`, BURROWER_GAP_MIN_COLS to BURROWER_GAP_MAX_COLS apart (closing up towards the end: enemy_ramp.h),
 * from `seed` (a stream of its own): floor three tiles wide with open air above, and never within
 * BURROWER_WALKER_CLEAR_PX of the patrol of a walker in `walkers` (NULL for none): a worm bursting out
 * of the floor where another one walks would be two worms in one place. Returns how many.
 */
int burrowers_place(BurrowerField *burrowers, const TileMap *map, uint32_t seed, int first_col, int last_col,
                    const PenguinField *walkers);

/* One tick, with `feet` his feet (bottom middle) and whether he stands on the floor (`grounded`). */
void burrowers_update(BurrowerField *burrowers, Vec2 feet, bool grounded);

/* The box it shoves and is struck in while it is out (BURROWER_RISE..GRAB); an empty rect when not. */
Rect burrower_rect(const Burrower *burrower);

/* Every burrower out and overlapping `area` recoils; how many. */
int burrowers_strike(BurrowerField *burrowers, Rect area);

/* The one out that touches `body`, or -1. */
/* Freezes every worm that is out of the floor and in reach of `area`: it stays as it is for FREEZE_SECONDS (freeze.h). How many. */
int burrowers_freeze(BurrowerField *burrowers, Rect area);

int burrowers_touching(const BurrowerField *burrowers, Rect body);

int burrowers_count(const BurrowerField *burrowers);

BurrowerPose burrower_pose(const Burrower *burrower);

#endif /* BERNIE_BURROWER_H */
