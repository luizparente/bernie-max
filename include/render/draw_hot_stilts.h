/*
 * draw_hot_stilts.[ch] - What holds the wooden decks and bamboo bridges up: red lacquer posts with cross braces under every one-way ledge (TILE_SHELF) of the Hot Springs, down to whatever is
 * below, so nothing floats. Drawn before the tiles, which cover where they meet.
 */
#ifndef BERNIE_DRAW_HOT_STILTS_H
#define BERNIE_DRAW_HOT_STILTS_H

#include <SDL.h>

#include "world/game.h"

void draw_hot_stilts(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_HOT_STILTS_H */
