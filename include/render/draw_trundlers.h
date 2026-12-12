/*
 * draw_trundlers.[ch] - The Elf Workshop's Tin Soldier Trundlers: a red- or blue-coated toy soldier with a tall black shako, a brass-buttoned coat with a white
 *   cross-belt, a rifle with a bayonet, and a clockwork key turning in its back, painted per pixel from parts (render/part_shapes.h) so it can tip over onto its
 *   back at any angle. The creature itself goes ice-blue when frozen (render/frost.h), and the glitter is added on top.
 */
#ifndef BERNIE_DRAW_TRUNDLERS_H
#define BERNIE_DRAW_TRUNDLERS_H

#include <SDL.h>

#include "npc/trundler.h"
#include "render/sprites.h"
#include "world/game.h"

/* The box the soldier is painted in: this many pixels either side of its middle (the farthest pixel of any pose, outline included, plus 2: border-tested). */
#define TRUNDLER_RADIUS 20

/* One soldier with its feet at screen pixel (sx, sy). */
void draw_trundler_at(SDL_Renderer *renderer, const Trundler *trundler, int sx, int sy);

void draw_trundlers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_TRUNDLERS_H */
