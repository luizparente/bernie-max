/*
 * draw_chuggers.[ch] - The Elf Workshop's Choo-Choo Chuggers: a toy locomotive with a cobalt boiler banded in brass, a tall black stack, a red cab under a gold
 *   roof (the weak part, with the stack), a glowing headlamp under a scowl, red wheels turning on connecting rods, and a cowcatcher of steel spikes with red tips
 *   (the dangerous part). Painted per pixel from parts (render/part_shapes.h) so it can tip onto its back. The creature itself goes ice-blue when frozen.
 */
#ifndef BERNIE_DRAW_CHUGGERS_H
#define BERNIE_DRAW_CHUGGERS_H

#include <SDL.h>

#include "npc/chugger.h"
#include "render/sprites.h"
#include "world/game.h"

/* The box the locomotive is painted in: this many pixels either side of its middle (the farthest pixel of any pose, outline included, plus 2: border-tested). */
#define CHUGGER_RADIUS 26

/* One locomotive with the middle of its bottom edge at screen pixel (sx, sy). */
void draw_chugger_at(SDL_Renderer *renderer, const Chugger *chugger, int sx, int sy);

void draw_chuggers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_CHUGGERS_H */
