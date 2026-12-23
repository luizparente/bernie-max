/*
 * draw_clock_hand.[ch] - The great clock hands sweeping past as platforms: blued steel edged in gold, the minute hand long with a spear point, the hour hand short with a pierced heart, both on a brass arbor.
 */
#ifndef BERNIE_DRAW_CLOCK_HAND_H
#define BERNIE_DRAW_CLOCK_HAND_H

#include <SDL.h>

#include <stdbool.h>

#include "world/clock_machines.h"

/* The hand with its arbor at screen (cx, cy), `angle` radians clockwise from XII; `hour` picks the shape. */
void draw_clock_hand_at(SDL_Renderer *renderer, int cx, int cy, float length, float angle, bool hour);

void draw_clock_hand(SDL_Renderer *renderer, const ClockMachine *hand, int origin_x);

#endif /* BERNIE_DRAW_CLOCK_HAND_H */
