/*
 * draw_water.[ch] - The water under the lake's ice, seen where a thin patch has broken.
 *
 * In every hole of a lake level the dark water slops a little below the ice: a surface that rides up and down in waves with a
 * white foam rim and sparkles, deepening to near-black at the bottom, with small chunks of ice bobbing on it. It is drawn in front of
 * Bernie (and of what falls in), so he is seen to go under. Whole pixels, quantised colours dithered into each other; a pure function of
 * the map and the time.
 */
#ifndef BERNIE_DRAW_WATER_H
#define BERNIE_DRAW_WATER_H

#include "presentation/fx.h"
#include "render/sprites.h"

/* The water of every hole on screen (a lake only: the caller checks). */
void draw_water(SDL_Renderer *renderer, const SpriteSheet *sheet, const TileMap *map, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_WATER_H */
