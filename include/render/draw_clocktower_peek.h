/*
 * draw_clocktower_peek.[ch] - The way into the Clocktower, past the finish pole of the stage before it (Arctic Falls): the tower itself, stone and brass under a snow-laden verdigris roof, its
 * clock stopped at two minutes to midnight, gears turning in the amber of its doorway, and a signpost, CLOCKTOWER, planted before it. Scenery only; everything stands on the floor line.
 */
#ifndef BERNIE_DRAW_CLOCKTOWER_PEEK_H
#define BERNIE_DRAW_CLOCKTOWER_PEEK_H

#include <SDL.h>

#include "render/sprites.h"

#define CLOCKTOWER_PEEK_COLS_AFTER_POLE 1
#define CLOCKTOWER_PEEK_WIDTH           80
#define CLOCKTOWER_PEEK_HEIGHT          88

/* `left_x` is the screen column of its left edge; its last row is floor_y - 1. */
void draw_clocktower_peek(SDL_Renderer *renderer, const SpriteSheet *sheet, int left_x, int floor_y, float time);

#endif /* BERNIE_DRAW_CLOCKTOWER_PEEK_H */
