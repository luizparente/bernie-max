/*
 * draw_clock_lift.[ch] - A chain lift: two chains over a pulley wheel above, a brass-bound deck below.
 */
#ifndef BERNIE_DRAW_CLOCK_LIFT_H
#define BERNIE_DRAW_CLOCK_LIFT_H

#include <SDL.h>

#include "world/clock_machines.h"

void draw_clock_lift(SDL_Renderer *renderer, const ClockMachine *lift, int origin_x);

#endif /* BERNIE_DRAW_CLOCK_LIFT_H */
