/*
 * draw_clock_gear.[ch] - A great gear: rim teeth, four spokes with daylight between them, a riveted hub, one tooth enamelled teal (the safe side) and the level riding ledge on its top.
 */
#ifndef BERNIE_DRAW_CLOCK_GEAR_H
#define BERNIE_DRAW_CLOCK_GEAR_H

#include <SDL.h>

#include <stdbool.h>

#include "render/clock_paint.h"
#include "world/clock_machines.h"

/* The wheel with its axle at screen (cx, cy). `turn` in radians. `ledge` draws the level platform it carries. */
void draw_clock_gear_at(SDL_Renderer *renderer, int cx, int cy, float radius, float turn, ClockMetal metal, bool ledge);

void draw_clock_gear(SDL_Renderer *renderer, const ClockMachine *gear, int origin_x);

#endif /* BERNIE_DRAW_CLOCK_GEAR_H */
