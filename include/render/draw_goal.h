/*
 * draw_goal.[ch] - The goal pole and the glow over it.
 */
#ifndef BERNIE_DRAW_GOAL_H
#define BERNIE_DRAW_GOAL_H

#include "render/sprites.h"
#include "world/game.h"

/* The candy-cane pole that ends the level, standing on the ground. */
void draw_goal(SDL_Renderer *renderer, const SpriteSheet *sheet,
               const Game *game, int origin_x, float time);

/* The star is a beacon: it glows, and the glow breathes. */
void draw_goal_glow(SDL_Renderer *renderer, const SpriteSheet *sheet,
                    const Game *game, int origin_x, float time);

#endif /* BERNIE_DRAW_GOAL_H */
