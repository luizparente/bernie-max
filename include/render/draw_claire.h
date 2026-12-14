/*
 * draw_claire.[ch] - Claire, Bernie's sister (npc/claire.h): her frame, from the same animation as his, drawn behind him.
 */
#ifndef BERNIE_DRAW_CLAIRE_H
#define BERNIE_DRAW_CLAIRE_H

#include "presentation/bernie_anim.h"
#include "render/sprites.h"
#include "world/game.h"

void draw_claire(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, const BernieAnim *anim, int origin_x);

#endif /* BERNIE_DRAW_CLAIRE_H */
