/*
 * sun_trail.h - The path a beam of sunlight has taken (the Sunlight Hand Mirror's cast, items/sunbeam.h): where it left his hand, every glance off a surface, and its head. It lives in the
 * one Fireball, so it is kept apart to leave fireball.h free of the beam's own header. No SDL.
 */
#ifndef BERNIE_SUN_TRAIL_H
#define BERNIE_SUN_TRAIL_H

#include <stdbool.h>

#include "core/geometry.h"
#include "core/tuning.h"

#define SUN_TRAIL_POINTS (SUN_BEAM_BOUNCES + 3)

typedef struct SunTrail {
    Vec2 point[SUN_TRAIL_POINTS];   /* the start, each glance, and (last) the head */
    int count;
    Vec2 way;                       /* the head's unit direction */
    float left;                     /* px of reach still to run */
    Rect sweep;                     /* what the light passed over in the last tick: what it strikes with */
    bool spent;                     /* it has run out: it flares next tick */
} SunTrail;

#endif /* BERNIE_SUN_TRAIL_H */
