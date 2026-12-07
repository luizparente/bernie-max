/*
 * draw_debug.[ch] - The F1 overlay: hitboxes and the tile grid.
 */
#ifndef BERNIE_DRAW_DEBUG_H
#define BERNIE_DRAW_DEBUG_H

#include <SDL.h>

#include "world/game.h"

void draw_debug(SDL_Renderer *renderer, const Game *game,
                int origin_x, int view_w);

#endif /* BERNIE_DRAW_DEBUG_H */
