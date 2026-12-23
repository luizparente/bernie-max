/*
 * draw_clock_pawl.[ch] - A spring escapement pawl on its block: cocked over a steel coil, flashing brass as its warning, then snapped down with a spark.
 */
#ifndef BERNIE_DRAW_CLOCK_PAWL_H
#define BERNIE_DRAW_CLOCK_PAWL_H

#include <SDL.h>

#include "world/clock_machines.h"

/* `state` 0 cocked, 1 warning, 2 snapped; the middle of its block at (cx, floor_y). */
void draw_clock_pawl_at(SDL_Renderer *renderer, int cx, int floor_y, int state);

void draw_clock_pawl(SDL_Renderer *renderer, const ClockMachine *pawl, int origin_x);

#endif /* BERNIE_DRAW_CLOCK_PAWL_H */
