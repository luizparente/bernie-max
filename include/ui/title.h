/*
 * title.h - The game's logo, "BERNIE MAX": a chunky display face of its own (not
 * the 5x7 font, which is for the counters and the menus), drawn pixel by pixel.
 *
 * Each letter is built from a few rounded boxes and thick strokes, rasterised at
 * the size asked for, and dressed in the classic 80s arcade-logo recipe:
 *   - a chrome face: a bright top, a hard horizon about half way down, and a
 *     light reflection below it, with a bevel catching the light on its upper
 *     left edges (BERNIE in ice, MAX in red-hot metal);
 *   - a solid extrusion below it, crimson under the ice and deep blue under the
 *     fire, with its own shading;
 *   - drifts of snow piled on every upward-facing top, and icicles hanging from
 *     the undersides;
 *   - a dark outline all round, and a dithered coloured halo outside that.
 * Then a shine sweeps across it now and then (title_shine()).
 *
 * No SDL: this only makes the pixels (ARGB, one picture per letter); render_menu.c
 * puts them on the screen and plays the entrance. The look depends on nothing
 * but the size, so it is the same every run.
 */
#ifndef BERNIE_TITLE_H
#define BERNIE_TITLE_H

#include <stdbool.h>
#include <stdint.h>

enum {
    TITLE_MAX_LETTERS = 12,
    TITLE_MIN_HEIGHT = 20,          /* the letters' height in pixels, smallest and... */
    TITLE_MAX_HEIGHT = 48           /* ...largest that are built */
};

typedef struct TitleLetter {
    char glyph;
    int word;               /* 0: BERNIE, 1: MAX */
    int x, y;               /* where the picture's top-left goes, from the logo's origin */
    int w, h;               /* the picture's size */
    int face_x, face_y;     /* where the letter's own top-left sits in it */
    uint32_t *argb;         /* w x h, 0xAARRGGBB; alpha 0 where nothing is */
    uint8_t *shine;         /* w x h: how much the shine lights each pixel, 0 .. 255 */
} TitleLetter;

typedef struct Title {
    int count;
    TitleLetter letters[TITLE_MAX_LETTERS];
    int height;             /* the letters' height */
    int width;              /* the whole of the lettering: from the first letter's left
                             * edge to the last one's right edge (not the halos) */
    int top, bottom;        /* what the logo takes up above and below the letters' tops
                             * and bottoms (snow, extrusion, icicles), with the outline */
} Title;

/*
 * Builds "BERNIE MAX" with letters `height` pixels tall (clamped to the range).
 * The first letter's face starts at x = 0 and the letters' tops are at y = 0 (the
 * pictures reach beyond, into negative x and y, for the snow and the halos).
 * False when out of memory (nothing is owned then).
 */
bool title_build(Title *title, int height);

/*
 * The same for any `text` (capitals A-Z that have a glyph and spaces; a letter
 * with no glyph is skipped, and at most TITLE_MAX_LETTERS are built). False for
 * a NULL title or text as well as out of memory.
 */
bool title_build_text(Title *title, int height, const char *text);
void title_free(Title *title);

/*
 * How lit by the shine the point (x, y) of the lettering is at `time` seconds:
 * 0 (not at all) to 1. A bright stripe with a thinner one behind it sweeps down
 * and to the right every few seconds, starting a little after the entrance.
 */
float title_shine(const Title *title, float time, int x, int y);

/*
 * Writes letter `index` as it looks at `time` into `out` (w x h): its picture with
 * the shine on. Returns false when the shine does not touch it (out is then its
 * plain picture).
 */
bool title_letter_at(const Title *title, int index, float time, uint32_t *out);

#endif /* BERNIE_TITLE_H */
