/*
 * draw_player.[ch] - Bernie: his frame, scarf and tuft.
 */
#ifndef BERNIE_DRAW_PLAYER_H
#define BERNIE_DRAW_PLAYER_H

#include "presentation/bernie_anim.h"
#include "render/sprites.h"

void draw_player(SDL_Renderer *renderer, const SpriteSheet *sheet,
                 const Player *player, const BernieAnim *anim,
                 int origin_x);

#endif /* BERNIE_DRAW_PLAYER_H */
