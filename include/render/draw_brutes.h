/*
 * draw_brutes.[ch] - Reindeer Stables' Stable Hand Brutes: a hulking stablehand, broad in the shoulder, in a patched shirt and a leather apron with crossed straps and brass buckles, thick gloves, a patched cap over a rough burlap mask with
 *   stitched eyeholes, and a heavy iron hay hook on a chain: dragged along the floor as it plods, whirled over its head as a blur for the half-second wind-up, brought down in a wide overhead arc for the swing. Painted per pixel from
 *   parts (render/part_shapes.h), lit from the upper right. The creature itself goes ice-blue when frozen.
 */
#ifndef BERNIE_DRAW_BRUTES_H
#define BERNIE_DRAW_BRUTES_H

#include <SDL.h>

#include "npc/brute.h"
#include "render/sprites.h"
#include "world/game.h"

/* One brute with its feet at screen pixel (sx, sy). */
void draw_brute_at(SDL_Renderer *renderer, const Brute *brute, int sx, int sy);

void draw_brutes(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_BRUTES_H */
