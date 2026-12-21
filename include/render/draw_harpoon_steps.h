/*
 * draw_harpoon_steps.[ch] - The steps the Narwhal Harpoon makes: the harpoon itself stands out of the wall, its tusk lying level across the cell that is the step, a little frost round the point where it bit, and in its
 * last second it flickers (it is about to let go).
 */
#ifndef BERNIE_DRAW_HARPOON_STEPS_H
#define BERNIE_DRAW_HARPOON_STEPS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_harpoon_steps(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_HARPOON_STEPS_H */
