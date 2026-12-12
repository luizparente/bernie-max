/*
 * draw_jumpers.[ch] - The Elf Workshop's Jack-in-the-Box Jumpers: a painted toy crate (cherry, teal, yellow or violet, brass-cornered, a star on its front)
 *   whose lid flies open on a brass coil spring topped by a grinning clown with a jester's cap, red puffs of hair, a red nose and scowling red eyes. Painted per
 *   pixel from parts (render/part_shapes.h) so the lid swings and the head lolls when it is hit. The creature itself goes ice-blue when frozen.
 */
#ifndef BERNIE_DRAW_JUMPERS_H
#define BERNIE_DRAW_JUMPERS_H

#include <SDL.h>

#include "npc/jumper.h"
#include "render/sprites.h"
#include "world/game.h"

/* The least half-width of the box (the crate's 8, the lid thrown back, the puffs of hair, the outline and 2): border-tested. */
#define JUMPER_PAINT_SIDE  14

/* The box (in pixels either side of its middle) the jumper is painted in at this extension. */
int jumper_paint_radius(float extension);

/* One jack-in-the-box with the middle of its crate's bottom at screen pixel (sx, sy). */
void draw_jumper_at(SDL_Renderer *renderer, const Jumper *jumper, int sx, int sy);

void draw_jumpers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_JUMPERS_H */
