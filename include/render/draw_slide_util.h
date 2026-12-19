/*
 * draw_slide_util.[ch] - The little drawing helpers every Glacier Slide painter shares: a filled box and a dot in a 0xRRGGBB colour (with an alpha when
 * wanted), and a line of whole pixels. (The shared draw_util helpers go through the frost filter and the tumble of creatures; these are plain.)
 */
#ifndef BERNIE_DRAW_SLIDE_UTIL_H
#define BERNIE_DRAW_SLIDE_UTIL_H

#include <SDL.h>
#include <stdint.h>

void slide_rect(SDL_Renderer *renderer, uint32_t rgb, int x, int y, int w, int h);

/* The same, drawn over what is behind it at `alpha` (0..255). */
void slide_rect_alpha(SDL_Renderer *renderer, uint32_t rgb, int alpha, int x, int y, int w, int h);

/* The same, added to what is behind it (glints and sparkles). */
void slide_rect_add(SDL_Renderer *renderer, uint32_t rgb, int alpha, int x, int y, int w, int h);

/* A line of 1 px squares of `thick` px from (x0, y0) to (x1, y1). */
void slide_line(SDL_Renderer *renderer, uint32_t rgb, int x0, int y0, int x1, int y1, int thick);

#endif /* BERNIE_DRAW_SLIDE_UTIL_H */
