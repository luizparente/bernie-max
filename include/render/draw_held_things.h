/*
 * draw_held_things.[ch] - The item in Bernie's hand, whichever it is (items/stage_item.h), but for the Icy Sword, which is
 *   a cane's (draw_held_cane.h) and goes partly behind him. Every item has its painter, which draws nothing for another;
 *   a new one is a line here.
 */
#ifndef BERNIE_DRAW_HELD_THINGS_H
#define BERNIE_DRAW_HELD_THINGS_H

#include "presentation/bernie_anim.h"
#include "render/sprites.h"
#include "world/game.h"

void draw_held_things(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, const BernieAnim *anim, int origin_x, float time);

#endif /* BERNIE_DRAW_HELD_THINGS_H */
