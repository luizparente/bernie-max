/*
 * draw_icicles.[ch] - Blizzard Pass's icicle clusters: three pointed teeth of ice, hanging under an overhang, trembling, falling.
 */
#ifndef BERNIE_DRAW_ICICLES_H
#define BERNIE_DRAW_ICICLES_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_icicle_at(SDL_Renderer *renderer, int sx, int top_y, int variant, float shake);

/* Any field of them: the Icebound Wreck's hang under its yardarms and rails, shake and fall on him exactly the same (they were simulated and shoved him, and never painted). */
void draw_icicle_field(SDL_Renderer *renderer, const IcicleField *field, int origin_x, int view_w);

void draw_icicles(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_ICICLES_H */
