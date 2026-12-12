/*
 * draw_warps.[ch] - The Elf Workshop's toy-chute warps: tin pipes with a brass lip that glow when he drops in or comes out, and the loft's flush grate.
 */
#ifndef BERNIE_DRAW_WARPS_H
#define BERNIE_DRAW_WARPS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_warps(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_WARPS_H */
