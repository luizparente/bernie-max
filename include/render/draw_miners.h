/*
 * draw_miners.[ch] - The five trapped elf miners of Abandoned Mine's Flooded Gallery. Trapped, one stands behind a heap of fallen rock (only the helmet with its lamp, the face and a raised hand show over it, the
 * lamp a little pool of warm light in the dark); when a blow lands the heap shudders and cracks, and the rocks tumble away; free, the miner is a stocky elf in grey overalls with straps and a belt, a gold helmet with its lamp, pointed ears, a ginger beard and
 * a pickaxe, waving it for joy now and then; the rubble is laid like loose stones, lit along their tops. Lit from the upper right, a dark outline, painted per pixel like the travelers.
 */
#ifndef BERNIE_DRAW_MINERS_H
#define BERNIE_DRAW_MINERS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* How far from its feet-middle the painter can reach (the heap, the raised pickaxe, a hop, the outline, the glow's core): the box a border test checks. */
#define MINER_REACH_X  13
#define MINER_REACH_UP 36

/* The miner and his heap (everything but the pool of light from his lamp): the part a border test checks. */
void draw_miner_body(SDL_Renderer *renderer, const Villager *miner, int sx, int sy, float time);

void draw_miner_at(SDL_Renderer *renderer, const SpriteSheet *sheet, const Villager *miner, int sx, int sy, float time);

void draw_miners(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_MINERS_H */
