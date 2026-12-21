/*
 * draw_snowlings.[ch] - The Snow Fort's Bucket-Helm Snowlings: a round snow creature under a dented tin bucket, a scarf, a carrot nose and a wooden spoon held like a spear. Hand-pixelled (render/snowling_art.h), inked, rim-lit, tumbled when thrown and iced when frozen.
 */
#ifndef BERNIE_DRAW_SNOWLINGS_H
#define BERNIE_DRAW_SNOWLINGS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

#include "npc/snowling.h"

/* One snowling with its feet at screen pixel (sx, sy). The box is SNOWLING_RADIUS (tuning.h) either side of its middle; border-tested. */
void draw_snowling_at(SDL_Renderer *renderer, const Snowling *snowling, int sx, int sy);

void draw_snowlings(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_SNOWLINGS_H */
