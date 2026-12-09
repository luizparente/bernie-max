/*
 * draw_lava.[ch] - The lava in the cave's pits: a moving lake, bubbles that swell and pop, a glow it throws on
 *   the rock round it, and a mild semi-transparent smoke rising from it.
 *
 * It is drawn in front of Bernie (and of what falls into it), so he is seen to sink under the surface. Everything
 * is whole pixels: the lake is a few quantised colours dithered into each other, the smoke is puffs of three
 * fixed transparencies with dithered edges. It is all a pure function of the map and the time: no state.
 */
#ifndef BERNIE_DRAW_LAVA_H
#define BERNIE_DRAW_LAVA_H

#include "presentation/fx.h"
#include "render/sprites.h"

/* The lakes and their smoke on screen (a cave only: the caller checks). */
void draw_lava(SDL_Renderer *renderer, const SpriteSheet *sheet, const TileMap *map, int origin_x, int view_w,
               float time);

#endif /* BERNIE_DRAW_LAVA_H */
