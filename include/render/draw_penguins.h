/*
 * draw_penguins.[ch] - The evil penguins: their frame, the stars of a dazed
 *   one, riding a present.
 */
#ifndef BERNIE_DRAW_PENGUINS_H
#define BERNIE_DRAW_PENGUINS_H

#include "presentation/fx.h"
#include "render/sprites.h"

void draw_penguins(SDL_Renderer *renderer, const SpriteSheet *sheet,
                   const Game *game, const Fx *fx, int origin_x,
                   int view_w);

#endif /* BERNIE_DRAW_PENGUINS_H */
