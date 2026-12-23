/*
 * wind.[ch] - Blizzard Pass's wind: a headwind that never lets up and gusts that come round on a cycle.
 *
 * The pass blows from the right, so every push is leftward (negative): moving right takes effort, and standing still slides him left. The steady
 * part is WIND_BASE_PX; a gust adds up to WIND_GUST_PX on top. A gust is a number's worth of the cycle (about every WIND_GUST_PERIOD seconds, each a
 * hash of its number early or late by up to WIND_GUST_JITTER, never the same twice): snow streaks and a rising howl for WIND_GUST_WARN_TIME (the
 * *warning*), then the push builds over WIND_GUST_RISE_TIME, holds its peak for WIND_GUST_HOLD_TIME and eases off over WIND_GUST_FALL_TIME. The push is
 * never more than WIND_BASE_PX + WIND_GUST_PX, which is below his run, so a gust slows him and never stops him.
 *
 * Shelters are the calm pockets behind rocks, ice walls and headstones (spans of x, no wind in them), and the staff's bell makes a calm bubble round
 * him for a moment (`wind_calm`). `fade` (1 at rest) lets the stage's end blow itself out. Everything that feels the wind asks `wind_push_at`: him
 * (in the air too), a skeleton's pace, an arrow's flight. No SDL.
 */
#ifndef BERNIE_WIND_H
#define BERNIE_WIND_H

#include <stdbool.h>
#include <stdint.h>

#include "core/tuning.h"

typedef struct Shelter {
    float x0;
    float x1;
} Shelter;

enum {
    WIND_EVENT_GUST = 1         /* a gust's howl has just begun (the warning): the sound of it */
};

typedef struct Wind {
    uint32_t seed;              /* the cycle's: which gust comes when */
    float time;                 /* seconds since the level began */
    float fade;                 /* 0..1: how much of the wind blows (1 until the end blows itself out) */
    Shelter shelters[MAX_SHELTERS];
    int shelter_count;
    Shelter lulls[MAX_PASS_CREVASSES];    /* spans where the gusts stay out and only the steady wind blows (over the crevasses) */
    int lull_count;
    float calm_x;               /* the bell's calm bubble: its middle (it follows him while it lasts)... */
    float calm_y;               /* ...its height... */
    float calm_left;            /* ...and the seconds it has left */
    float calm_radius;
    uint8_t events;             /* of the last tick (wind_update clears them) */
} Wind;

void wind_init(Wind *wind, uint32_t seed);

/* One tick. */
void wind_update(Wind *wind);

/* 0 .. 1: how far into a gust it is (the push above the steady wind, as a share of WIND_GUST_PX). */
float wind_gust(const Wind *wind);

/* 0 .. 1: the howl and the streaks: they rise before the push does (WIND_GUST_WARN_TIME) and stay through the peak. */
float wind_warning(const Wind *wind);

/* The wind's strength now in px/s (always >= 0, before any shelter), faded by `fade`. */
float wind_strength(const Wind *wind);

/* A calm pocket from `x0` to `x1` (world px). False when full. */
bool wind_add_shelter(Wind *wind, float x0, float x1);

/* A span from `x0` to `x1` (world px) where the gusts do not blow, only the steady wind. False when full. */
bool wind_add_lull(Wind *wind, float x0, float x1);

/* Is the world x in a lull? */
bool wind_in_lull(const Wind *wind, float x);

/* Is the world x in a shelter, or in the bell's calm bubble? */
bool wind_sheltered(const Wind *wind, float x);

/* The push at world `x` in px/s: negative (leftward), 0 in a shelter or the bubble, the steady wind alone in a lull. */
float wind_push_at(const Wind *wind, float x);

/* The calm running out (wind_update does it; where no wind blows, the staff's rule does). */
void wind_calm_tick(Wind *wind);

/* The bell calms the air within WIND_CALM_RADIUS of `x` for `seconds` (the longer of this and what is left). */
void wind_calm(Wind *wind, float x, float y, float seconds);

/* The bubble goes where he goes: moves its middle to (x, y) while it lasts (nothing if it is gone). */
void wind_calm_follow(Wind *wind, float x, float y);

/* Is the point inside the bubble (a circle of BELL_CALM_RADIUS_PX round its middle)? */
bool wind_calm_covers(const Wind *wind, float x, float y);

/* How much of the wind blows, 0 (none) .. 1. */
void wind_set_fade(Wind *wind, float fade);

#endif /* BERNIE_WIND_H */
