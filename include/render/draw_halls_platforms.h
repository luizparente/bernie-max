/*
 * draw_halls_platforms.[ch] - What he rides or crosses in the Snow Queen's Halls: the floating crystal platforms (held up on a column of light), the glass lifts on their chains and the prism-lit
 * bridges, which are only there once their socket burns.
 */
#ifndef BERNIE_DRAW_HALLS_PLATFORMS_H
#define BERNIE_DRAW_HALLS_PLATFORMS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_halls_platforms(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_HALLS_PLATFORMS_H */
