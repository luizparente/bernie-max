/*
 * draw_clock_spikes.[ch] - A spiked drum on two floor brackets: rows of steel spikes rolling round it.
 */
#ifndef BERNIE_DRAW_CLOCK_SPIKES_H
#define BERNIE_DRAW_CLOCK_SPIKES_H

#include <SDL.h>

#include "world/clock_machines.h"

void draw_clock_spikes(SDL_Renderer *renderer, const ClockMachine *drum, int origin_x);

#endif /* BERNIE_DRAW_CLOCK_SPIKES_H */
