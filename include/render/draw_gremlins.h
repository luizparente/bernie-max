/*
 * draw_gremlins.[ch] - Abandoned Mine's Coal Gremlins: a small hunched thing made of soot, walking on its knuckles with a sack of coal lumps on its back, big pointed ears, a jagged pale-toothed grin and two
 *   amber eyes that burn in the dark (the glints that show past his light are drawn by draw_mine_glints.c). Painted per pixel from parts (render/part_shapes.h) so it can be flung and tumble.
 *   The creature itself goes ice-blue when frozen (render/frost.h).
 */
#ifndef BERNIE_DRAW_GREMLINS_H
#define BERNIE_DRAW_GREMLINS_H

#include <SDL.h>

#include "npc/gremlin.h"
#include "render/sprites.h"
#include "world/game.h"

/* The box the gremlin is painted in: this many pixels either side of its middle (the farthest pixel of any pose, outline included, plus 2: border-tested). */
#define GREMLIN_RADIUS 15

/* One gremlin with its feet at screen pixel (sx, sy). */
void draw_gremlin_at(SDL_Renderer *renderer, const Gremlin *gremlin, int sx, int sy);

void draw_gremlins(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_GREMLINS_H */
