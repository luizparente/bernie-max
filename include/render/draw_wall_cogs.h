/*
 * draw_wall_cogs.[ch] - The Elf Workshop's wall gears: a brass gear on the face of a wall, its six teeth (the very boxes that hurt) swinging round.
 */
#ifndef BERNIE_DRAW_WALL_COGS_H
#define BERNIE_DRAW_WALL_COGS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_wall_cogs(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_WALL_COGS_H */
