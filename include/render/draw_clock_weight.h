/*
 * draw_clock_weight.[ch] - A falling counterweight: an iron drum with brass bands on a chain over a pulley.
 */
#ifndef BERNIE_DRAW_CLOCK_WEIGHT_H
#define BERNIE_DRAW_CLOCK_WEIGHT_H

#include <SDL.h>

#include "world/clock_machines.h"

void draw_clock_weight(SDL_Renderer *renderer, const ClockMachine *weight, int origin_x);

#endif /* BERNIE_DRAW_CLOCK_WEIGHT_H */
