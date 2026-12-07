/*
 * text.h - Draws the bitmap font (font.h) onto an SDL renderer: whole pixels,
 * a dark outline all round, a face that may shade from the top row to the
 * bottom, and a solid extrusion below for the chunky arcade look.
 */
#ifndef BERNIE_TEXT_H
#define BERNIE_TEXT_H

#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

#include "ui/font.h"

typedef struct TextStyle {
    uint32_t face[FONT_H];  /* 0xRRGGBB of each bitmap row, top to bottom */
    uint32_t top;           /* a lit pixel with none above it takes this... */
    bool top_edge;          /* ...when this is set */
    uint32_t outline;       /* grown one px (two on a big scale) round the face */
    bool outlined;
    uint32_t extrude;       /* the solid side of the letters, `depth` px deep */
    int depth;              /* screen pixels of it (0: none) */
    int alpha;              /* 0..255, for fading a whole text in */
    float slant;            /* italic: each row up shifts right this many bitmap pixels */
} TextStyle;

/* A single-colour face with a lighter top edge and an outline: the counters'. */
TextStyle text_style_plain(uint32_t outline, uint32_t face, uint32_t top);

/*
 * One glyph with its top-left at (x, y), each bitmap pixel `scale` screen
 * pixels square (not necessarily a whole number). A character the font lacks
 * draws nothing.
 */
void text_draw_glyph(SDL_Renderer *renderer, char c, int x, int y, float scale,
                     const TextStyle *style);

/* A line of text, its top-left at (x, y), with a whole-number scale. */
void text_draw(SDL_Renderer *renderer, const char *text, int x, int y, int scale,
               const TextStyle *style);

/* The width of `text` on screen, at `scale`. */
int text_width(const char *text, int scale);

#endif /* BERNIE_TEXT_H */
