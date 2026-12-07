/*
 * draw_held_cane.[ch] - The candy cane in Bernie's hand, and the streak and
 *   star of its sword strike.
 */
#ifndef BERNIE_DRAW_HELD_CANE_H
#define BERNIE_DRAW_HELD_CANE_H

#include "presentation/bernie_anim.h"
#include "render/sprites.h"

/*
 * The cane in his hand: carried, wound back for a throw, or swung. Drawn in
 * two passes: a blade pointing back over his shoulder goes behind him
 * (`behind`), everything else in front.
 */
void draw_held_cane(SDL_Renderer *renderer, const SpriteSheet *sheet,
                    const Player *player, const BernieAnim *anim,
                    int origin_x, bool behind);

#endif /* BERNIE_DRAW_HELD_CANE_H */
