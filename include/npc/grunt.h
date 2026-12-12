/*
 * grunt.h - The Gumdrop Grunts of Gingerbread Village.
 *
 * A wobbly jelly gumdrop, in a colour of its own (rolled once, at spawn), that ambles to and fro on the street about the place it began
 * (GRUNT_PATROL_RADIUS_PX) and turns round at a ledge or a wall: it never walks off an edge. Touching it as it walks shoves him like a
 * penguin (game_grunts.h). A somersault that lands on it (player_stomp_rect) FLATTENS it and gives him a small bounce
 * (GRUNT_STOMP_BOUNCE); the fist, the boomerang, the fireball and every other blow FLING it off, jelly and all. The Icy Sword freezes it where
 * it stands for FREEZE_SECONDS (freeze.h): then it shoves no one. A stomped grunt is flung off at the same instant (nothing waits before the throw); every flung grunt flies the penguin's arc (fling.h) and is gone for good only once it is out of the screen.
 *
 * `grunt_pose` says how it looks now (the squash and stretch of the wobble, the ice): the painter and the effects both draw from that
 * one answer. No SDL.
 */
#ifndef BERNIE_GRUNT_H
#define BERNIE_GRUNT_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum GruntState {
    GRUNT_WALKING,      /* the amble: harmful to touch */
    GRUNT_FLUNG         /* struck or stomped: thrown at once, through everything and out of the screen  */
} GruntState;

/* What happened in the last tick (bits of Grunt.events), for the effects and the sounds. */
enum {
    GRUNT_EVENT_STEP = 1,       /* a wobbly step */
    GRUNT_EVENT_STOMPED = 2,    /* flattened by a stomp */
    GRUNT_EVENT_STRUCK = 4,     /* flung by a blow */
    GRUNT_EVENT_FROZEN = 8,     /* the Icy Sword has just frozen it */
    GRUNT_EVENT_THAWED = 16     /* it is let go */
};

typedef struct Grunt {
    bool active;
    GruntState state;
    Body body;
    int facing;             /* -1 or +1 */
    int colour;             /* 0..GRUNT_COLOURS-1, fixed at spawn */
    float home_x;           /* the middle of its patrol */
    float walk_distance;    /* px walked: the wobble's phase */
    float next_step;        /* px of walking at which the next step sounds */
    float timer;            /* seconds in the state (squashed, flung) */
    float frozen;           /* seconds of ice left (freeze.h); 0 = not frozen */
    uint8_t events;
} Grunt;

typedef struct GruntField {
    FlingScreen screen;     /* what is on screen, so that a flung grunt is not gone until it is out of it (set every tick) */
    Grunt items[MAX_GRUNTS];
} GruntField;

typedef struct GruntPose {
    float stretch;          /* -1 squashed wide and low .. +1 stretched tall and thin: the wobble of the walk */
    float frozen;           /* 0 not frozen .. 1 just frozen */
} GruntPose;

void grunts_clear(GruntField *grunts);

/* Puts one standing with its feet at `feet`, its colour rolled from `seed`. False when the field is full. */
bool grunts_add(GruntField *grunts, Vec2 feet, Facing facing, uint32_t seed);

/*
 * Grunts along the street in columns `first_col`..`last_col`: on flat ground three tiles wide with GRUNT_AIR_ROWS of open air over it,
 * GRUNT_GAP_MIN_COLS to GRUNT_GAP_MAX_COLS apart (times `gap_percent`/100), closing up towards the end (enemy_ramp.h), from `seed` (a stream of
 * its own). Returns how many.
 */
int grunts_place(GruntField *grunts, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);

/* One tick. */
void grunts_update(GruntField *grunts, const TileMap *map);

Rect grunt_rect(const Grunt *grunt);

/* Flings every walking grunt whose box overlaps `area`, toward `dir` (-1 or +1); how many. */
int grunts_strike(GruntField *grunts, Rect area, int dir);

/* Flattens every walking grunt whose box overlaps `area` (the stomp); how many. */
int grunts_stomp(GruntField *grunts, Rect area);

/* Freezes every walking grunt not already frozen whose box overlaps `area`; how many. */
int grunts_freeze(GruntField *grunts, Rect area);

/* The walking, unfrozen grunt touching `body` (the first), or -1. */
int grunts_touching(const GruntField *grunts, Rect body);

int grunts_count(const GruntField *grunts);

GruntPose grunt_pose(const Grunt *grunt);

#endif /* BERNIE_GRUNT_H */
