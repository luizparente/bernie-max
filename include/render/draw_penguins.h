/*
 * draw_penguins.[ch] - The evil penguins: their frame, the stars of a dazed
 *   one, riding a present.
 */
#ifndef BERNIE_DRAW_PENGUINS_H
#define BERNIE_DRAW_PENGUINS_H

#include "presentation/fx.h"
#include "render/sprites.h"

/* Three little stars circling the head of a dazed walker (a penguin or a worm), `origin_x` the screen x of the world's 0. */
void draw_penguin_daze_stars(SDL_Renderer *renderer, const Penguin *penguin, int origin_x);

/* Draws the penguins of the field (the worms of the cave are draw_worms.h's). */
void draw_penguins(SDL_Renderer *renderer, const SpriteSheet *sheet,
                   const Game *game, const Fx *fx, int origin_x,
                   int view_w);

#endif /* BERNIE_DRAW_PENGUINS_H */
