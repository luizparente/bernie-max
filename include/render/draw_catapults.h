/*
 * draw_catapults.[ch] - The Snow Fort's catapults: a wooden throwing arm on a brick terrace, the snowball in the air, and the falling-shadow marker where it will land.
 */
#ifndef BERNIE_DRAW_CATAPULTS_H
#define BERNIE_DRAW_CATAPULTS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* One machine with its terrace top at screen y `feet` and its middle at screen x `sx`; `arm` 0 (down) .. 1 (wound back); `broken` leaves a wreck. Inside CATAPULT_WIDTH x CATAPULT_HEIGHT plus the arm's reach (CATAPULT_REACH px up and either side). */
void draw_catapult_at(SDL_Renderer *renderer, const SpriteSheet *sheet, int sx, int feet, float arm, bool broken, bool loaded);

#define CATAPULT_REACH 30

void draw_catapults(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_CATAPULTS_H */
