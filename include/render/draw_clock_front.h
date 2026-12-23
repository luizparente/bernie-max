/*
 * draw_clock_front.[ch] - The nearest things in the Clocktower: steam from the valves, dust motes, falling drops of oil, now and then a spark, chains with counterweights swaying from above and the
 * dark brass of great wheels in the upper corners. They keep to the top and the edges, so nothing that matters is hidden behind them.
 */
#ifndef BERNIE_DRAW_CLOCK_FRONT_H
#define BERNIE_DRAW_CLOCK_FRONT_H

#include <SDL.h>

#include "world/game.h"

void draw_clock_front(SDL_Renderer *renderer, const Game *game, int camera_px, int view_w, float time);

#endif /* BERNIE_DRAW_CLOCK_FRONT_H */
