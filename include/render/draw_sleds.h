/*
 * draw_sleds.[ch] - Blizzard Pass's wrecked sleds: a broken wooden sled on its side, snow in its seat, standing on the ground (two columns by one row of rock tiles in the map): a snowball rolling off one is thrown up.
 */
#ifndef BERNIE_DRAW_SLEDS_H
#define BERNIE_DRAW_SLEDS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_sleds(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_SLEDS_H */
