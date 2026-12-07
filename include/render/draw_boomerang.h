/*
 * draw_boomerang.[ch] - The golden boomerang: lying on its spot, held in his
 *   hand and in flight.
 */
#ifndef BERNIE_DRAW_BOOMERANG_H
#define BERNIE_DRAW_BOOMERANG_H

#include "presentation/fx.h"
#include "render/sprites.h"

/*
 * ---- The golden boomerang ------------------------------------------------------
 * Stuck in the snow it glows softly and now and then a star twinkles on it, so
 * it can be found. In the air it turns, trailing a streak of fading copies of
 * itself (each turned back a step, so the streak shows the spin) and a golden
 * glow; in his hand it rests tilted, and in the wind-up it spins up in his
 * fist, brighter as he gets nearer to letting go.
 */
void draw_boomerang_item(SDL_Renderer *renderer, const SpriteSheet *sheet,
                         const BoomerangPickup *item, int origin_x,
                         int view_w, float time);

void draw_boomerang_flight(SDL_Renderer *renderer, const SpriteSheet *sheet,
                           const Game *game, const Fx *fx, int origin_x);

void draw_held_boomerang(SDL_Renderer *renderer, const SpriteSheet *sheet,
                         const Player *player, const BernieAnim *anim,
                         int origin_x, float time);

#endif /* BERNIE_DRAW_BOOMERANG_H */
