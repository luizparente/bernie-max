/*
 * draw_digits.[ch] - Big arcade digits (and the dollar sign) in the 5x7 font
 *   with an outline and a bright face.
 */
#ifndef BERNIE_DRAW_DIGITS_H
#define BERNIE_DRAW_DIGITS_H

#include <SDL.h>

/*
 * ---- The countdown after a fall ----------------------------------------------
 * Big arcade digits in the middle of the screen: a 5x7 bitmap font drawn with
 * a dark outline and a bright face under a lighter top edge. Each number pops
 * in a little larger and settles. (Only digits: there is no other text.)
 */
/* One counter glyph (a digit, or GLYPH_DOLLAR) with its top-left at (x, y), each
 * bitmap pixel `scale` px square: the font of font.h, an outline, a face and a
 * lighter top edge. */
enum { GLYPH_DOLLAR = 10 };         /* after the ten digits */

void draw_digit(SDL_Renderer *renderer, int digit, int x, int y, float scale,
                uint32_t outline, uint32_t face, uint32_t top);

#endif /* BERNIE_DRAW_DIGITS_H */
