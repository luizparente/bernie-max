/*
 * draw_clock_rail.[ch] - A platform on a horizontal brass rail: the rail bolted along the wall, a trolley on two wheels carrying a teal-topped deck.
 */
#ifndef BERNIE_DRAW_CLOCK_RAIL_H
#define BERNIE_DRAW_CLOCK_RAIL_H

#include <SDL.h>

#include "world/clock_machines.h"

void draw_clock_rail(SDL_Renderer *renderer, const ClockMachine *rail, int origin_x);

#endif /* BERNIE_DRAW_CLOCK_RAIL_H */
