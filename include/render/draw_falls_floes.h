/*
 * draw_falls_floes.[ch] - Arctic Falls' drifting ice floes: the catwalk movers the generator lays over some water gaps, painted as slabs of glazed turquoise ice with a snow cap and a jagged underside that rock a pixel as they drift. They are what he stands on, so they are painted.
 */
#ifndef BERNIE_DRAW_FALLS_FLOES_H
#define BERNIE_DRAW_FALLS_FLOES_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_falls_floes(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_FALLS_FLOES_H */
