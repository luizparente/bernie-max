/*
 * font.h - The 5x7 arcade bitmap font: the letters, digits and few marks the
 * menu, the countdown and the money counter are written in.
 *
 * Data only, no SDL (text.h draws it). Capitals are all there is: lower case
 * is shown as capitals.
 */
#ifndef BERNIE_FONT_H
#define BERNIE_FONT_H

#include <stdbool.h>

enum {
    FONT_W = 5,         /* a glyph's bitmap, in bitmap pixels */
    FONT_H = 7,
    FONT_ADVANCE = FONT_W + 1   /* from one glyph's left edge to the next's */
};

/*
 * The seven rows of the glyph for `c`, each FONT_W characters of '0' and '1'
 * (a lit pixel is '1'), or NULL when the font has no such character. A space
 * is a blank glyph. Besides the space: A-Z (a-z the same), 0-9 and
 * $ . , ! ? ' - : / + < >  (the last two are solid arrowheads, for a cursor).
 */
const char *const *font_glyph(char c);

/* True when every character of `text` has a glyph. */
bool font_can_write(const char *text);

/* The width of `text` in bitmap pixels (its glyphs and the gaps between them). */
int font_text_columns(const char *text);

#endif /* BERNIE_FONT_H */
