/*
 * draw_halls_doors.[ch] - The doors of the Snow Queen's throne room: two tall leaves of silver and frosted glass in a gold-leaf arch, a great snowflake split between them.
 */
#ifndef BERNIE_DRAW_HALLS_DOORS_H
#define BERNIE_DRAW_HALLS_DOORS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_halls_doors(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_HALLS_DOORS_H */
