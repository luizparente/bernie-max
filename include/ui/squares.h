/*
 * squares.h - A page of the options menu that is a choice of squares: five to a row, in one or more sections (the
 * wardrobe's pieces, wardrobe.h; the one section of the items, items_page.h), under a line for each section's name.
 *
 * The squares are laid out from the counts themselves, so a list that grows adds rows, and what does not fit is
 * scrolled to: the page is a window of `view_h` pixels on the whole layout, and it follows the cursor. Left and right go
 * along a row and up and down from row to row (all wrapping). All positions are pixels of the layout, from its top
 * left; render/draw_squares.h draws it. No SDL.
 */
#ifndef BERNIE_SQUARES_H
#define BERNIE_SQUARES_H

#include "core/geometry.h"
#include "core/input.h"

enum {
    SQUARES_COLS = 5,
    SQUARES_CELL = 38,              /* a square's side: Bernie in the tallest hat */
    SQUARES_PITCH = 42,             /* from one square to the next, both ways */
    SQUARES_SECTION_GAP = 6,        /* under the last row of a section */
    SQUARES_MARGIN = 3,             /* room round the layout for the cursor's frame */
    SQUARES_W = 2 * SQUARES_MARGIN + SQUARES_COLS * SQUARES_PITCH - (SQUARES_PITCH - SQUARES_CELL)
};

typedef struct SquareGrid {
    int sections;
    int (*count)(int section);      /* how many squares there are in one */
    int heading_h;                  /* the line over a section's squares */
    int view_h;                     /* how much of the layout is seen at once */
} SquareGrid;

typedef struct SquareCursor {
    int section;                /* where the cursor is... */
    int index;                  /* ...and which of its squares */
    int scroll;                 /* the layout's row at the top of the window */
} SquareCursor;

/* A square, and the top of a section's heading, in the layout. */
Rect squares_cell(const SquareGrid *grid, int section, int index);
int squares_heading_y(const SquareGrid *grid, int section);

/* The whole layout's height, and the farthest it scrolls. */
int squares_height(const SquareGrid *grid);
int squares_scroll_max(const SquareGrid *grid);

/* Puts the cursor on a square, with the window already there. */
void squares_open(const SquareGrid *grid, SquareCursor *cursor, int section, int index);

/* One tick: moves the cursor by the arrows and glides the window after it. Whether it moved. */
bool squares_update(const SquareGrid *grid, SquareCursor *cursor, const Input *input);

#endif /* BERNIE_SQUARES_H */
