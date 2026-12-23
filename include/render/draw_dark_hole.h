/*
 * draw_dark_hole.[ch] - The hole that opens at the end of the Snow Queen's Halls: broken floor round a drop into black, a sickly light far down, chips of the floor still falling in.
 */
#ifndef BERNIE_DRAW_DARK_HOLE_H
#define BERNIE_DRAW_DARK_HOLE_H

#include <SDL.h>

/* From screen column x, `w` px wide, its lip on row y, down to the bottom of the screen. */
void draw_dark_hole(SDL_Renderer *renderer, int x, int y, int w, float time);

#endif /* BERNIE_DRAW_DARK_HOLE_H */
