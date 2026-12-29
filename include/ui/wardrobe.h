/*
 * wardrobe.h - The wardrobe of the options menu: every garment Bernie can wear (player/outfit.h),
 * each in a square, five to a row, under the heading of its piece (HAT, SCARF, SHIRT, PANTS).
 *
 *     HAT
 *     [ ] [ ] [ ] [ ] [ ]
 *     [ ] [ ] [ ] [ ] [ ]
 *     SCARF
 *     [ ] ...
 *
 * The squares are laid out from the lists themselves, so a list that grows adds rows, and what does
 * not fit is scrolled to: the page is a window of WARDROBE_VIEW_H pixels on the whole layout, and it
 * follows the cursor. Left and right go along a row and up and down from row to row (all wrapping);
 * choosing puts the garment on at once, and the wardrobe stays open to try another. All positions
 * are pixels of the layout, from its top left; render/render_wardrobe.c draws it. No SDL.
 */
#ifndef BERNIE_WARDROBE_H
#define BERNIE_WARDROBE_H

#include <stdbool.h>

#include "core/geometry.h"
#include "core/input.h"
#include "player/outfit.h"

enum {
    WARDROBE_COLS = 5,
    WARDROBE_CELL = 38,             /* a square's side: Bernie in the tallest hat */
    WARDROBE_PITCH = 42,            /* from one square to the next, both ways */
    WARDROBE_HEADING_H = 14,        /* the line of a piece's name, over its squares */
    WARDROBE_SECTION_GAP = 6,       /* under the last row of a piece */
    WARDROBE_MARGIN = 3,            /* room round the layout for the cursor's frame */
    WARDROBE_W = 2 * WARDROBE_MARGIN + WARDROBE_COLS * WARDROBE_PITCH - (WARDROBE_PITCH - WARDROBE_CELL),
    WARDROBE_VIEW_H = 136           /* how much of the layout is seen at once */
};

typedef struct Wardrobe {
    int piece;                  /* the cursor: an OutfitPiece... */
    int index;                  /* ...and which of its garments */
    int scroll;                 /* the layout's row at the top of the window */
} Wardrobe;

/* Opens it at the top, with the cursor on the hat he wears (or on no hat). */
void wardrobe_open(Wardrobe *wardrobe, const Outfit *outfit);

/* One tick: moves the cursor, puts on what is chosen (in `outfit`) and scrolls. Returns MENU_EVENT_* bits (ui/menu.h). */
unsigned wardrobe_update(Wardrobe *wardrobe, Outfit *outfit, const Input *input);

/* The square of a garment, and the top of a piece's heading, in the layout. */
Rect wardrobe_cell(int piece, int index);
int wardrobe_heading_y(int piece);

/* The whole layout's height, and the farthest it scrolls. */
int wardrobe_height(void);
int wardrobe_scroll_max(void);

#endif /* BERNIE_WARDROBE_H */
