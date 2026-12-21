/*
 * snowling.h - The Bucket-Helm Snowlings of the Snow Fort: the basic walkers.
 *
 * A small, round snow creature with twig arms, coal eyes, a carrot nose and a dented tin bucket for a helmet, a wooden spoon held like a spear. It marches about the place it began
 * (SNOWLING_PATROL_PX), stiff and determined, its bucket rattling at every step; at the end of its patrol, at a wall or at a ledge it STOPS and its bucket rattles for SNOWLING_PAUSE_TIME and then it turns (it
 * never marches off an edge). When he is within SNOWLING_JAB_TRIGGER_PX ahead of it and level, it plants its feet and draws the spoon back (WINDUP, SNOWLING_JAB_WINDUP: the telegraph) and thrusts
 * (THRUST, the spoon reaches SNOWLING_JAB_REACH_PX past its front: touching the spoon hurts like touching the snowling); a touch always shoves him like a penguin (game_snowlings.h). Its scarf is red, green or blue,
 * rolled once at spawn with the dents in its bucket. Every blow FLINGS it (fling.h), a somersault that lands on it too; the Icy Sword freezes it. `snowling_pose` says how it looks now: the painter and the effects draw from that one answer. No SDL.
 */
#ifndef BERNIE_SNOWLING_H
#define BERNIE_SNOWLING_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum SnowlingState {
    SNOWLING_MARCHING,      /* the patrol: harmful to touch */
    SNOWLING_PAUSED,        /* stopped at the end of its patrol: the bucket rattles, then it turns */
    SNOWLING_WINDUP,        /* the spoon drawn back: the telegraph */
    SNOWLING_THRUST,        /* the spoon out */
    SNOWLING_FLUNG          /* struck: thrown at once, through everything and out of the screen */
} SnowlingState;

/* What happened in the last tick (bits of Snowling.events), for the effects and the sounds. */
enum {
    SNOWLING_EVENT_STEP = 1,        /* a step: the bucket clanks */
    SNOWLING_EVENT_WINDUP = 2,      /* it has drawn the spoon back */
    SNOWLING_EVENT_THRUST = 4,      /* the spoon goes out */
    SNOWLING_EVENT_STRUCK = 8,      /* flung by a blow */
    SNOWLING_EVENT_FROZEN = 16,     /* the Icy Sword has just frozen it */
    SNOWLING_EVENT_THAWED = 32      /* it is let go */
};

typedef struct Snowling {
    bool active;
    SnowlingState state;
    Body body;
    int facing;             /* -1 or +1: the way it is going */
    int variant;            /* 0 red scarf, 1 green, 2 blue: fixed at spawn */
    float home_x;           /* the middle of its patrol */
    float walk_distance;    /* px marched: the legs' phase */
    float next_step;        /* px of walking at which the next clank sounds */
    float timer;            /* seconds in the state, or flown (flung) */
    float cooldown;         /* seconds until it may jab again */
    float frozen;           /* seconds of ice left (freeze.h); 0 = not frozen */
    uint8_t events;
} Snowling;

typedef struct SnowlingField {
    FlingScreen screen;     /* what is on screen, so that a flung snowling is not gone until it is out of it (set every tick) */
    Snowling items[MAX_SNOWLINGS];
} SnowlingField;

typedef struct SnowlingPose {
    float legs;             /* -1 .. +1: which foot is forward */
    float rattle;           /* -1 .. +1: the shiver of the bucket (when it clanks a step or stands rattling) */
    float jab;              /* 0 spoon held low .. 1 drawn back: the windup's build; the thrust is `thrust` */
    float thrust;           /* 0 .. 1: the spoon's reach (during the thrust) */
    float frozen;           /* 0 not frozen .. 1 just frozen */
} SnowlingPose;

void snowlings_clear(SnowlingField *snowlings);

/* Puts one standing with its feet at `feet`, its scarf rolled from `seed`. False when the field is full. */
bool snowlings_add(SnowlingField *snowlings, Vec2 feet, Facing facing, uint32_t seed);

/*
 * Snowlings along the floor in columns `first_col`..`last_col`: on firm flat floor three tiles wide with SNOWLING_AIR_ROWS of open air over it, SNOWLING_GAP_MIN_COLS to SNOWLING_GAP_MAX_COLS
 * apart (times `gap_percent`/100), closing up towards the end (enemy_ramp.h), from `seed` (a stream of its own). Returns how many.
 */
int snowlings_place(SnowlingField *snowlings, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);

/* One tick; `him` is his body (it jabs at him when he is near). */
void snowlings_update(SnowlingField *snowlings, const TileMap *map, Rect him);

Rect snowling_rect(const Snowling *snowling);

/* The box that hurts: the body, and the spoon in front of it while it is out. */
Rect snowling_hurt_rect(const Snowling *snowling);

/* Flings every snowling whose box overlaps `area`, toward `dir` (-1 or +1); how many. */
int snowlings_strike(SnowlingField *snowlings, Rect area, int dir);

/* Freezes every snowling not already frozen whose box overlaps `area`; how many. */
int snowlings_freeze(SnowlingField *snowlings, Rect area);

/* The unfrozen snowling whose body or spoon touches `body` (the first), or -1. */
int snowlings_touching(const SnowlingField *snowlings, Rect body);

int snowlings_count(const SnowlingField *snowlings);

SnowlingPose snowling_pose(const Snowling *snowling);

#endif /* BERNIE_SNOWLING_H */
