/*
 * draw_clock_doors.[ch] - The Cuckoo Sentries' little clock doors: carved houses on their brackets, each on a wooden post that stands on the floor below. Shut while the bird is in, the flaps beat as it calls, flung open with the perch out while it is abroad, and left so for good once it has been knocked away.
 */
#ifndef BERNIE_DRAW_CLOCK_DOORS_H
#define BERNIE_DRAW_CLOCK_DOORS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* One door with the middle of its bracket's foot at screen (sx, bottom); `state` 0 shut, 1 ajar, 2 open. */
void draw_clock_door_at(SDL_Renderer *renderer, int state, int sx, int bottom);

/* The wooden posts under the clocks: behind the floor, the works and everyone (drawn before the tiles). Nothing solid: he walks past them. */
void draw_clock_door_posts(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w);

void draw_clock_doors(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_CLOCK_DOORS_H */
