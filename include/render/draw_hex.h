/*
 * draw_hex.[ch] - The Witch's hex: a ball of green fire with a grin in it, trailing smoke and sparks behind the way it flies.
 */
#ifndef BERNIE_DRAW_HEX_H
#define BERNIE_DRAW_HEX_H

#include <SDL.h>

/* Its middle at screen (x, y), flying at `heading` radians (0 right, + down). */
void draw_hex(SDL_Renderer *renderer, int x, int y, float heading, float time);

#endif /* BERNIE_DRAW_HEX_H */
