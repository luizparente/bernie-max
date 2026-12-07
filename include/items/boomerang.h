/*
 * boomerang.h - The golden boomerang: the one stuck in the snow, and its flight.
 *
 * A level has exactly one boomerang lying in it, stuck in the snow like the
 * candy canes, but it is found on a snowman's platform: right beside one of the
 * snowmen, somewhere between 10% and 30% of the way through the level
 * (see BoomerangPickup). Standing in front of it and ducking takes it
 * (player.h); from then on Shift throws it.
 *
 * The flight is a fixed curve, laid out from where it left his hand and a
 * direction, as a function of how far through the flight it is (`u`, 0 to 1):
 *
 *   x = range * sin(pi u)            out to the far end at u = 1/2, back by u = 1
 *   y = -lift * sin(pi u^skew)       flat going out; the rise comes late, so the
 *                                    way back rides higher: a slanted ellipse
 *
 * Seen from the side, as a boomerang is in a platformer, that is how a thrown
 * one goes: straight ahead at first, bending up and over at the far end, and
 * home along a higher line. The speed along it is natural too: fastest as it
 * leaves, almost still at the turn, fastest again as it comes in.
 *
 * To bring it home to wherever his hand has got to, the curve is drawn towards
 * his hand as it goes, ever more strongly (u^3): the first half is the same
 * whatever he does, and at u = 1 it is exactly in his hand. It is caught early
 * if it comes within reach of his hand in the last third.
 *
 * A wall in its way on the outward leg (a brick; presents just break) turns it
 * round at once, easing onto the way back. It passes through everything on the
 * way back. No SDL.
 */
#ifndef BERNIE_BOOMERANG_H
#define BERNIE_BOOMERANG_H

#include <stdbool.h>
#include <stdint.h>

#include "world/debris.h"
#include "npc/penguin.h"
#include "core/geometry.h"
#include "npc/snowman.h"
#include "world/tilemap.h"
#include "core/tuning.h"

/* ---- The one stuck in the snow ------------------------------------------- */

typedef struct BoomerangPickup {
    bool active;        /* false once taken (or when a level has none) */
    Vec2 base;          /* where it meets the snow: x is its middle */
    bool flipped;       /* its free arm points left rather than right (looks only) */
    float tilt;         /* degrees it leans from upright, + toward +x (looks only) */
} BoomerangPickup;

/*
 * (A fallback when a range has no snowman.) Puts the level's boomerang in the first suitable spot found from a random
 * column between `first_col` and `last_col` (flat snowy ground with open air
 * above, the same ground a cane needs), searching on to the right and then from
 * `first_col`. The place depends only on `seed`. Returns false, leaving it
 * inactive, when there is no such spot in the range.
 */
bool boomerang_pickup_place(BoomerangPickup *item, const TileMap *map,
                            uint32_t seed, int first_col, int last_col);

/*
 * Sticks it on the platform of one of the snowmen in `snowmen` whose column is
 * between `first_col` and `last_col`: one picked at random, and a stone of its
 * platform BOOMERANG_BESIDE_COLS to one side or the other of it (one tile away
 * if that is not possible), a stone with open air above. A present there is
 * made a brick, so it cannot be broken from under the boomerang. The place
 * depends only on `seed` and the layout. Returns false, leaving it inactive,
 * when no snowman in the range has such a stone.
 */
bool boomerang_pickup_place_by_snowman(BoomerangPickup *item, TileMap *map,
                                       const SnowmanField *snowmen,
                                       uint32_t seed, int first_col,
                                       int last_col);

/* Sticks it in the snow by hand (tests, the test room), upright. */
void boomerang_pickup_set(BoomerangPickup *item, Vec2 base, bool flipped,
                          float tilt);

/* The box it takes up, for standing in front of it. */
Rect boomerang_pickup_rect(const BoomerangPickup *item);

/* True when `body` is in front of it (and it is still there). */
bool boomerang_pickup_touching(const BoomerangPickup *item, Rect body);

/* ---- In the air ------------------------------------------------------------ */

/* What happened to it in the last tick (bits of Boomerang.events). */
enum {
    BOOMERANG_EVENT_LAUNCHED = 1,   /* it has just left his hand */
    BOOMERANG_EVENT_TURNED = 2,     /* it has just reached the far end */
    BOOMERANG_EVENT_CLINK = 4,      /* it struck a wall and turned back early */
    BOOMERANG_EVENT_HIT = 8,        /* it broke a present or knocked a penguin out */
    BOOMERANG_EVENT_CAUGHT = 16     /* it has just landed in his hand */
};

typedef struct Boomerang {
    bool flying;
    int dir;            /* -1 or +1: the way it was thrown */
    Vec2 origin;        /* where it left his hand */
    Vec2 pos;           /* its middle now */
    float u;            /* how far through the flight, 0 to 1 */
    float spin;         /* degrees turned so far (+ clockwise on screen) */
    Vec2 snap;          /* a leftover jump from turning at a wall, easing away */
    bool bounced;       /* it has turned back at a wall */
    bool fresh;         /* launched this tick: the first update only shows it */
    uint8_t events;     /* BOOMERANG_EVENT_* of the last update; 0 at rest */
} Boomerang;

/*
 * The curve alone: where it is, from its origin, `u` of the way through a throw
 * toward `dir`, with nobody to bring it home to (dx is toward `dir`, dy down).
 */
Vec2 boomerang_curve(float u, int dir);

/* Throws it from `origin` toward `dir` (-1 or +1). */
void boomerang_launch(Boomerang *boomerang, Vec2 origin, int dir);

/*
 * Advances a flying boomerang one tick toward `hand`, where he holds it out
 * now. (The tick it was launched in it only shows the launch, in `events`.)
 * It breaks the presents it crosses (their fragments go to `debris`) and
 * knocks out the penguins in `penguins` (either may be NULL); it ends, caught,
 * when it reaches the hand. Does nothing when it is not flying.
 */
void boomerang_update(Boomerang *boomerang, Vec2 hand, TileMap *map,
                      DebrisPool *debris, PenguinField *penguins);

/* The box it hits things with. */
Rect boomerang_rect(const Boomerang *boomerang);

/* The way it is moving now, -1 or +1, by how its curve is going. */
int boomerang_heading(const Boomerang *boomerang);

#endif /* BERNIE_BOOMERANG_H */
