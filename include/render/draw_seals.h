/*
 * draw_seals.[ch] - Arctic Falls' five trapped seal pups (the villager field again): a round white pup with big shiny eyes, a black nose and whiskers, sitting up with its flippers at its sides, in a pocket
 *   of ice (four furs: white, silver, cream, blue-grey). A blow cracks the pocket (it shakes, its cracks spread) and the pup is free: it hops for joy with its flippers up and a smile.
 */
#ifndef BERNIE_DRAW_SEALS_H
#define BERNIE_DRAW_SEALS_H

#include <SDL.h>

#include "npc/villager.h"
#include "render/sprites.h"
#include "world/game.h"

#define SEAL_REACH_X  10    /* the pocket is 16 wide... */
#define SEAL_REACH_UP 26    /* ...and 24 tall, and a hop of the free pup is HOP px more */

/* One pup with its feet at screen pixel (sx, sy); border-tested within SEAL_REACH_X / SEAL_REACH_UP. */
void draw_seal_at(SDL_Renderer *renderer, const Villager *pup, int sx, int sy, float time);

void draw_seals(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_SEALS_H */
