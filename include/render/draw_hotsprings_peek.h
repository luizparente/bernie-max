/*
 * draw_hotsprings_peek.[ch] - The way into the Hot Springs, to be seen past the finish pole of the stage before (the Clocktower): the snow giving way to a jade pool that steams, a red lantern
 * post, the dark volcanic rock with a snow pine and bamboo, a bamboo spout pouring, a baby snow monkey peeping, and a planted signpost, HOT SPRINGS. Scenery only.
 */
#ifndef BERNIE_DRAW_HOTSPRINGS_PEEK_H
#define BERNIE_DRAW_HOTSPRINGS_PEEK_H

#include <SDL.h>

#include "render/sprites.h"

/* The box it is painted in: its left edge at `left_x`, its last row on floor_y - 1. */
#define HOTSPRINGS_PEEK_WIDTH  80
#define HOTSPRINGS_PEEK_HEIGHT 88

void draw_hotsprings_peek(SDL_Renderer *renderer, const SpriteSheet *sheet, int left_x, int floor_y, float time);

#endif /* BERNIE_DRAW_HOTSPRINGS_PEEK_H */
