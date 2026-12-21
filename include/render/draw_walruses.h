/*
 * draw_walruses.[ch] - Arctic Falls' Walrus Bruisers: a huge brown walrus with a whiskered muzzle pad and two long ivory tusks. Hand-pixelled frames (walrus_art.h), one drawing per pose and none
 * stretched: it plods on two steps, rears up on its flippers with its mouth open to bellow, presses to the ice in the slam, and reels with a ring of stars when the first blow lands. Painted through the
 * shape canvas, so it can be flung and tumble; the creature itself goes ice-blue when frozen (render/frost.h). The box is WALRUS_RADIUS pixels either side of its middle (border-tested).
 */
#ifndef BERNIE_DRAW_WALRUSES_H
#define BERNIE_DRAW_WALRUSES_H

#include <SDL.h>

#include "npc/walrus.h"
#include "render/sprites.h"
#include "world/game.h"

/* One walrus with its feet at screen pixel (sx, sy). */
void draw_walrus_at(SDL_Renderer *renderer, const Walrus *walrus, int sx, int sy);

void draw_walruses(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_WALRUSES_H */
