/*
 * draw_money.[ch] - The money counter in the top-right corner and the coins
 *   flying to it.
 */
#ifndef BERNIE_DRAW_MONEY_H
#define BERNIE_DRAW_MONEY_H

#include "presentation/fx.h"
#include "render/sprites.h"

/* "$ 123" in the top-right corner, and the coins flying into it. */
void draw_money(SDL_Renderer *renderer, const SpriteSheet *sheet,
                const Fx *fx, int view_w);

#endif /* BERNIE_DRAW_MONEY_H */
