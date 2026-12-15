/*
 * draw_rope_bridges.[ch] - Blizzard Pass's rope bridges over the crevasses: planks strung between two posts, the walkway sagging and swaying a little in the wind, a hand-rope on each side. The shelf tiles are the floor (they never move); the planks are painted a pixel up or down with the sway, never more.
 */
#ifndef BERNIE_DRAW_ROPE_BRIDGES_H
#define BERNIE_DRAW_ROPE_BRIDGES_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_rope_bridges(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_ROPE_BRIDGES_H */
