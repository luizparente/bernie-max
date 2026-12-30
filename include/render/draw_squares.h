/*
 * draw_squares.[ch] - What the pages of squares (ui/squares.h: the wardrobe, the items) are drawn with: the panel with its
 * name, its line of keys and a window on the layout, a square, the marks on it, and the bar that shows how far down the window is.
 */
#ifndef BERNIE_DRAW_SQUARES_H
#define BERNIE_DRAW_SQUARES_H

#include <SDL.h>
#include <stdbool.h>

#include "ui/squares.h"

enum { SQUARES_FLOOR_H = 7 };       /* a square's floor, that he stands on */

/*
 * The panel in the middle of a screen `view_w` wide, `line_h` rows of it kept free between the name and the window. Returns
 * the window, where the squares go: clip to it, and move them up by what is scrolled.
 */
SDL_Rect draw_squares_panel(SDL_Renderer *renderer, const SquareGrid *grid, int view_w, const char *heading, const char *hint, int line_h, float time);

/* The bar beside the window (nothing when there is nothing to scroll to). */
void draw_squares_bar(SDL_Renderer *renderer, const SquareGrid *grid, const SquareCursor *cursor, SDL_Rect window);

/* An empty square with its top left at (x, y): the wall and the floor of a little room. */
void draw_square_room(SDL_Renderer *renderer, int x, int y);

/* Its edge over what stands in it, dull when `grey`: gold with a tick when it is the `chosen` one; and the cursor's bright, breathing frame when it is `under_cursor`. */
void draw_square_marks(SDL_Renderer *renderer, int x, int y, bool grey, bool chosen, bool under_cursor, float time);

#endif /* BERNIE_DRAW_SQUARES_H */
