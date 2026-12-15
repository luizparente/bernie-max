/*
 * draw_ledge_cracks.[ch] - The cracks that spread through Blizzard Pass's crumbling ice ledges the moment they are stepped on: white hairlines that branch across the ice, chips breaking off its edge, and in the last tenth of a second the pieces dropping. One ledge breaks CRUMBLE_SECONDS after the first step.
 */
#ifndef BERNIE_DRAW_LEDGE_CRACKS_H
#define BERNIE_DRAW_LEDGE_CRACKS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_ledge_cracks(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_LEDGE_CRACKS_H */
