/*
 * draw_digits.[ch] - Big arcade digits (and the dollar sign) in the 5x7 font
 *   with an outline and a bright face.
 */
#include "render/draw_digits.h"

#include "render/text.h"

void draw_digit(SDL_Renderer *renderer, int digit, int x, int y, float scale,
                uint32_t outline, uint32_t face, uint32_t top)
{
    const TextStyle style = text_style_plain(outline, face, top);
    text_draw_glyph(renderer, digit == GLYPH_DOLLAR ? '$' : (char)('0' + digit), x,
                    y, scale, &style);
}
