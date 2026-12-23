/*
 * draw_halls_supports.[ch] - The pillars and chains that hold the halls' ledges (world/halls_supports.h): a slim fluted column of silver with a gold capital and a small foot, or two gold eyes and a
 * chain up into the vault. Behind the mirrors and everything that stands before them.
 */
#ifndef BERNIE_RENDER_DRAW_HALLS_SUPPORTS_H
#define BERNIE_RENDER_DRAW_HALLS_SUPPORTS_H

#include <SDL.h>

#include "world/game.h"

void draw_halls_supports(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w);

#endif
