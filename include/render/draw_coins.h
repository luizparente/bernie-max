/*
 * draw_coins.[ch] - Coins popping out of presents and falling, with their
 *   shadows.
 */
#ifndef BERNIE_DRAW_COINS_H
#define BERNIE_DRAW_COINS_H

#include "presentation/fx.h"
#include "render/sprites.h"

void draw_coins(SDL_Renderer *renderer, const SpriteSheet *sheet,
                const Game *game, const Fx *fx, int origin_x, int view_w);

#endif /* BERNIE_DRAW_COINS_H */
