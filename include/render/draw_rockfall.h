/*
 * draw_rockfall.[ch] - Abandoned Mine's falling rock: the stalactite fangs on the roof (they shake and shed dust before they drop), the dust over a cave-in rock's column before it falls, pebbles, the larger
 * rocks and the rolling boulders with a gold seam in them. Painted under the dark, in the rock's own cool greys. Render only.
 */
#ifndef BERNIE_DRAW_ROCKFALL_H
#define BERNIE_DRAW_ROCKFALL_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_rockfall(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_ROCKFALL_H */
