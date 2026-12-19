/*
 * gremlin.h - The Coal Gremlins of Abandoned Mine.
 *
 * A small soot-black walker with two amber eyes, hunched on its knuckles, that patrols a floor or a rail about the place it began (GREMLIN_PATROL_RADIUS_PX), turns round at a ledge or a wall and
 * never walks off an edge. In the dark of the mine only its eye glints can be seen a little beyond his light (GREMLIN_EYE_SEEN_PX; draw_mine_glints.c). Touching it as it walks shoves him like a penguin
 * (game_gremlins.h). Every blow (fist, boomerang, fireball, torch, the somersault, a stomp) FLINGS it away on the penguin's arc (fling.h), thrown at the instant of the blow and gone only once off the screen;
 * the Icy Sword freezes it for FREEZE_SECONDS. `gremlin_pose` is the one answer to how it looks now. No SDL.
 */
#ifndef BERNIE_GREMLIN_H
#define BERNIE_GREMLIN_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum GremlinState {
    GREMLIN_WALKING,        /* the patrol: harmful to touch */
    GREMLIN_FLUNG           /* struck: thrown at once, through everything and out of the screen */
} GremlinState;

/* What happened in the last tick (bits of Gremlin.events), for the effects and the sounds. */
enum {
    GREMLIN_EVENT_STEP = 1,         /* a scrabbling step */
    GREMLIN_EVENT_STRUCK = 2,       /* flung by a blow */
    GREMLIN_EVENT_FROZEN = 4,       /* the Icy Sword has just frozen it */
    GREMLIN_EVENT_THAWED = 8,
    GREMLIN_EVENT_TURNED = 16       /* it turned round at a ledge or a wall (and hissed) */
};

typedef struct Gremlin {
    bool active;
    GremlinState state;
    Body body;
    int facing;             /* -1 or +1 */
    int build;              /* 0..2: how stooped it is, fixed at spawn (a little variety) */
    float home_x;           /* the middle of its patrol */
    float walk_distance;    /* px walked: the gait's phase */
    float next_step;
    float timer;            /* seconds flung */
    float frozen;           /* seconds of ice left; 0 = not frozen */
    uint8_t events;
} Gremlin;

typedef struct GremlinField {
    FlingScreen screen;     /* what is on screen (set every tick) */
    Gremlin items[MAX_GREMLINS];
} GremlinField;

typedef struct GremlinPose {
    float bob;              /* -1..1: the hunch of the gait, one beat a step */
    float frozen;           /* 0 not frozen .. 1 just frozen */
    bool flung;
} GremlinPose;

void gremlins_clear(GremlinField *gremlins);

/* Puts one standing with its feet at `feet`, its build rolled from `seed`. False when the field is full. */
bool gremlins_add(GremlinField *gremlins, Vec2 feet, Facing facing, uint32_t seed);

/*
 * Adds gremlins along columns `first_col`..`last_col` on flat ground three tiles wide with open air over it, GREMLIN_GAP_MIN_COLS..MAX apart (times `gap_percent`/100), closing up towards the end of
 * the level `level_first`..`level_last` (enemy_ramp.h), from `seed` (a stream of its own). It does not clear the field: the generator calls it for each stretch. Returns how many.
 */
int gremlins_place(GremlinField *gremlins, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent, int level_first, int level_last);

void gremlins_update(GremlinField *gremlins, const TileMap *map);

Rect gremlin_rect(const Gremlin *gremlin);

/* Flings every walking gremlin whose box overlaps `area`, toward `dir`; how many. */
int gremlins_strike(GremlinField *gremlins, Rect area, int dir);

int gremlins_freeze(GremlinField *gremlins, Rect area);

/* The walking, unfrozen gremlin touching `body` (the first), or -1. */
int gremlins_touching(const GremlinField *gremlins, Rect body);

int gremlins_count(const GremlinField *gremlins);

GremlinPose gremlin_pose(const Gremlin *gremlin);

#endif /* BERNIE_GREMLIN_H */
