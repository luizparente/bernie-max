/*
 * draw_travelers.[ch] - The five frozen travelers of Blizzard Pass's graveyard. Frozen, one stands inside a jagged block of blue-white ice (hooded cloak and pack washed pale behind the
 * glass, a lantern in the raised hand still glowing a faint amber through it); when a blow lands the ice cracks; set free the traveler is a bundled figure in one of four cloak
 * colours, the lantern burning bright and held high, hopping for joy now and then. Lit from the upper right, a dark outline, painted per pixel like the other creatures.
 */
#ifndef BERNIE_DRAW_TRAVELERS_H
#define BERNIE_DRAW_TRAVELERS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* How far from its feet-middle the painter can reach (the ice block, the lantern held high, a hop, the outline): the box a border test checks. */
#define TRAVELER_REACH_X  11
#define TRAVELER_REACH_UP 38

void draw_traveler_at(SDL_Renderer *renderer, const SpriteSheet *sheet, const Villager *traveler, int sx, int sy, float time);

void draw_travelers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_TRAVELERS_H */
