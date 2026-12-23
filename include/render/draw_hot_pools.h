/*
 * draw_hot_pools.[ch] - The scalding pools (world/hot_pools.h): milky jade water in dithered depths, a froth line that shows how hot it is, drifting skins of light, bubbles that rise and burst
 * into rings, a warm glow and low steam. Never flat green.
 */
#ifndef BERNIE_DRAW_HOT_POOLS_H
#define BERNIE_DRAW_HOT_POOLS_H

#include <SDL.h>

#include "world/game.h"

void draw_hot_pools(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_HOT_POOLS_H */
