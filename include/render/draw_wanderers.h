/*
 * draw_wanderers.[ch] - Blizzard Pass's Bone Wanderers: an unarmed skeleton in tattered rags, shuffling with its arms out; or the heap of bones it will rise from. Painted per pixel (skeleton_parts.h).
 */
#ifndef BERNIE_DRAW_WANDERERS_H
#define BERNIE_DRAW_WANDERERS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

#define SKELETON_RADIUS 48      /* of the box every skeleton kind is painted in: farthest pixel of the worst pose + 2 (a flying sword, 24 px out and 50 up, is the worst) */
#define SKELETON_MID_UP 19      /* the box's middle, in px above the feet */

/* One wanderer with its feet at screen (sx, sy). */
/* A whole field of them. */
void draw_wanderer_field(SDL_Renderer *renderer, const WandererField *field, int origin_x, int view_w);

void draw_wanderer_at(SDL_Renderer *renderer, const Wanderer *wanderer, int sx, int sy);

void draw_wanderers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_WANDERERS_H */
