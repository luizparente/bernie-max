/*
 * draw_clock_pendulum.[ch] - A great pendulum: a bolted pivot bracket, a brass rod, a broad engraved bob (with a teal riding cap when it is one to stand on), the dotted arc it sweeps and the glints trailing it.
 */
#ifndef BERNIE_DRAW_CLOCK_PENDULUM_H
#define BERNIE_DRAW_CLOCK_PENDULUM_H

#include <SDL.h>

#include "world/clock_machines.h"

/* The arc (behind everything that moves) and then the pendulum. */
void draw_clock_pendulum(SDL_Renderer *renderer, const ClockMachine *pendulum, int origin_x);

#endif /* BERNIE_DRAW_CLOCK_PENDULUM_H */
