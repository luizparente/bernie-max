/*
 * draw_pups.[ch] - The Snow Fort's five captive sled-dog pups, in cells of ice bars under the maze's lid (they are the stage's villagers: any blow opens a cell).
 */
#ifndef BERNIE_DRAW_PUPS_H
#define BERNIE_DRAW_PUPS_H

#include <SDL.h>

#include "npc/villager.h"
#include "render/sprites.h"
#include "world/game.h"

#define PUP_RADIUS 20       /* the painter's box: this many px either side of the pup's middle (cell, bars and hop included) */

/* One pup (and its cell, while it is shut) with its feet at screen pixel (sx, sy). */
void draw_pup_at(SDL_Renderer *renderer, VillagerPose pose, int sx, int sy, float time);

/* The cell alone, for whoever else is shut in one (Barney): its back wall goes behind the captive, its bars in front; `crack` 0..1 as it breaks. It is
 * `half` px wide either side of (sx, sy). */
void draw_pup_cell_back(SDL_Renderer *renderer, int half, int sx, int sy);
void draw_pup_cell_front(SDL_Renderer *renderer, int half, int sx, int sy, float crack, float time);

void draw_pups(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_PUPS_H */
