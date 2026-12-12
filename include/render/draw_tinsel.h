/*
 * draw_tinsel.[ch] - The Elf Workshop's tangled tinsel: strands of foil and wire hanging from the roof, swinging when he brushes them, glittering.
 */
#ifndef BERNIE_DRAW_TINSEL_H
#define BERNIE_DRAW_TINSEL_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_tinsel(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_TINSEL_H */
