/*
 * draw_swoopers.[ch] - Abandoned Mine's Gravebat Swoopers: a grave-pale, ash-grey bat with a skull-like face, big hollow ears and thin wings of bone and membrane. Asleep it hangs upside down from the roof wrapped in its
 *   wings like a shroud, its eyes dark; woken, its eyes FLASH gold, then it spreads its wings and dives with them beating, nose down going in and up coming out. Painted per pixel from parts
 *   (render/part_shapes.h). The creature itself goes ice-blue when frozen (render/frost.h).
 */
#ifndef BERNIE_DRAW_SWOOPERS_H
#define BERNIE_DRAW_SWOOPERS_H

#include <SDL.h>

#include "npc/swooper.h"
#include "render/sprites.h"
#include "world/game.h"

/* The box a swooper is painted in: this many pixels either side of its middle (the farthest pixel of any pose, outline included, plus 2: border-tested). */
#define SWOOPER_RADIUS 22

/* One swooper whose box's middle is at screen pixel (sx, sy). */
void draw_swooper_at(SDL_Renderer *renderer, const Swooper *swooper, int sx, int sy);

void draw_swoopers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_SWOOPERS_H */
