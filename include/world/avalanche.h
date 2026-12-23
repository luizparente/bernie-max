/*
 * avalanche.[ch] - Blizzard Pass's giant snowballs.
 *
 * Huge snowballs (SNOWBALL_RADIUS_PX, some with skulls and bones in them) roll in from the RIGHT along the ground, at irregular intervals, while he is on the Avalanche Slope
 * (a gap of SNOWBALL_GAP_MIN..MAX seconds) and on the Summit Ridge (back to back: SNOWBALL_RIDGE_GAP_*). Each is announced for SNOWBALL_WARN_TIME: a rumble, the
 * slope shaking, a shadow at the right edge of the screen (`avalanche_warning`). Then it rolls in from just off the right edge at AVALANCHE_SPEED, following the ground: it
 * rolls over a step up to SNOWBALL_CLIMB_PX, drops off a ledge, and BURSTS against anything higher (a rock, a wall). A SLED (a wrecked sled standing on the ground, a one-row hump) launches
 * a ball that rolls off it (SLED_KICK): it flies on and lands on a higher lane, if one is there. The ball is a hazard to everything in its way: touching it throws him back, and it
 * flings every skeleton it meets (game_avalanche.h). He jumps it or waits in an alcove (a pocket in the rock too high for it to roll into). No SDL.
 */
#ifndef BERNIE_AVALANCHE_H
#define BERNIE_AVALANCHE_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/rng.h"
#include "core/tuning.h"
#include "world/tilemap.h"

#define MAX_SLEDS    24
#define MAX_AVALANCHE_ZONES 4

typedef enum SnowballState {
    SNOWBALL_WARNING,       /* announced: not there yet */
    SNOWBALL_ROLLING,
    SNOWBALL_BURSTING       /* broken against a wall: falling apart */
} SnowballState;

enum {
    SNOWBALL_EVENT_WARN = 1,        /* the warning has just begun (the rumble) */
    SNOWBALL_EVENT_ENTER = 2,       /* it has just come on screen */
    SNOWBALL_EVENT_BURST = 4,       /* it has just broken on a wall */
    SNOWBALL_EVENT_SLED = 8,        /* a sled has just thrown it up */
    SNOWBALL_EVENT_LAND = 16        /* it has come down hard (a jump or a drop) */
};

typedef struct Snowball {
    bool active;
    SnowballState state;
    Vec2 pos;               /* its middle */
    Vec2 vel;
    float timer;            /* seconds in the state */
    float roll;             /* radians turned (the painter) */
    bool bones;             /* it carries skulls and bones */
    int variant;            /* which bones (rolled once) */
    int last_sled;          /* the sled it was last thrown up by (-1 none: it is not thrown twice by one) */
    uint8_t events;
    float frozen;           /* seconds held still (stopped time: world/game_time_stop.h) */
} Snowball;

typedef struct Sled {
    int col;                /* its first column... */
    int cols;               /* ...and how wide (its bricks are in the map) */
} Sled;

typedef struct AvalancheZone {
    int first_col;
    int last_col;
    bool ridge;             /* back to back */
} AvalancheZone;

typedef struct AvalancheField {
    Rng rng;
    float wait;             /* seconds to the next ball (counts down while he is in a zone) */
    Snowball items[MAX_SNOWBALLS];
    Sled sleds[MAX_SLEDS];
    int sled_count;
    AvalancheZone zones[MAX_AVALANCHE_ZONES];
    int zone_count;
} AvalancheField;

void avalanche_init(AvalancheField *field, uint32_t seed);

/* Balls come while his column is in [first_col, last_col]. False when full. */
bool avalanche_add_zone(AvalancheField *field, int first_col, int last_col, bool ridge);

/* A sled over columns [col, col + cols) (the caller writes its bricks). False when full. */
bool avalanche_add_sled(AvalancheField *field, int col, int cols);

/* The zone that column `col` is in (index), or -1. */
int avalanche_zone_at(const AvalancheField *field, int col);

/* One tick, with the screen's world edges and his x. Balls roll in at `screen_right`. */
void avalanche_update(AvalancheField *field, const TileMap *map, float screen_left, float screen_right, float target_x);

/* The ball's box (a square round its middle). */
Rect snowball_rect(const Snowball *ball);

/* The rolling or bursting ball touching `body` (the first rolling one), or -1. */
int avalanche_touching(const AvalancheField *field, Rect body);

/* 0 .. 1: how loud the warning is (the strongest one now): the rumble, the shake and the shadow. */
float avalanche_warning(const AvalancheField *field);

int avalanche_rolling(const AvalancheField *field);

#endif /* BERNIE_AVALANCHE_H */
