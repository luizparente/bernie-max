/*
 * draw_hot_rocks.[ch] - The volcanic rock spikes (the game's SpikeField, in the springs' dress): jagged black basalt with a lit right edge, a hot mineral crust at its foot and a glint on each
 * point so it reads even in steam.
 */
#ifndef BERNIE_DRAW_HOT_ROCKS_H
#define BERNIE_DRAW_HOT_ROCKS_H

#include <SDL.h>

#include "world/game.h"

void draw_hot_rocks(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_HOT_ROCKS_H */
