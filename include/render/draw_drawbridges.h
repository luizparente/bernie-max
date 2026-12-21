/*
 * draw_drawbridges.[ch] - The Snow Fort's drawbridges: a leaf of frozen planks hinged at the far bank, chains to a gate pillar, and the lever box before the gap.
 */
#ifndef BERNIE_DRAW_DRAWBRIDGES_H
#define BERNIE_DRAW_DRAWBRIDGES_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_drawbridges(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_DRAWBRIDGES_H */
