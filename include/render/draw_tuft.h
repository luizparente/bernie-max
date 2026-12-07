/*
 * draw_tuft.[ch] - The tuft of hair on Bernie's head.
 */
#ifndef BERNIE_DRAW_TUFT_H
#define BERNIE_DRAW_TUFT_H

#include <SDL.h>

#include "presentation/bernie_anim.h"

/*
 * The cowlick: a small curl of hair standing up from the crown, two pixels wide
 * for its first two rows and one above, rows shifted by the spring in the
 * animation, a lit tip, a dark brown line round it.
 */
void draw_tuft(SDL_Renderer *renderer, const BernieAnim *anim, bool flip,
               int cell_x, int cell_y);

#endif /* BERNIE_DRAW_TUFT_H */
