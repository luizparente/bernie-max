/*
 * draw_fort_movers.[ch] - The Snow Fort's sliding ice blocks: a slab of ice on a steel rail across a moat, the one-way top he rides on.
 */
#ifndef BERNIE_DRAW_FORT_MOVERS_H
#define BERNIE_DRAW_FORT_MOVERS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_fort_movers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_FORT_MOVERS_H */
