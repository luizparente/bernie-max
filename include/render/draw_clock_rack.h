/*
 * draw_clock_rack.[ch] - A sliding gear rack: a toothed steel bar running out of a brass guide, teal along the top where he stands.
 */
#ifndef BERNIE_DRAW_CLOCK_RACK_H
#define BERNIE_DRAW_CLOCK_RACK_H

#include <SDL.h>

#include "world/clock_machines.h"

void draw_clock_rack(SDL_Renderer *renderer, const ClockMachine *rack, int origin_x);

#endif /* BERNIE_DRAW_CLOCK_RACK_H */
