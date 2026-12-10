/*
 * draw_canes.[ch] - Candy canes planted in the snow.
 */
#ifndef BERNIE_DRAW_CANES_H
#define BERNIE_DRAW_CANES_H

#include "presentation/bernie_anim.h"
#include "render/sprites.h"

/*
 * The planted canes. They are drawn after Bernie, so he walks behind them:
 * they are a layer in front of the action, though they never get in his way.
 */
void draw_canes(SDL_Renderer *renderer, const SpriteSheet *sheet,
                const CaneField *canes, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_CANES_H */
