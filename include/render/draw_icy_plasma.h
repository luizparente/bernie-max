/*
 * draw_icy_plasma.[ch] - The faint blue plasma that plays round the Icy Sword.
 *
 * "A subtle blue plasma effect around it, but very little": a handful of tiny cyan sparks that drift up and flicker out along the blade, and now
 * and then a short crackle of a zigzag one pixel wide. Never more than a few pixels lit at once. Whole pixels, a pure function of where the
 * blade is and the time: no state, nothing remembered between frames.
 */
#ifndef BERNIE_DRAW_ICY_PLASMA_H
#define BERNIE_DRAW_ICY_PLASMA_H

#include <SDL.h>

/* The plasma along a blade from (x0, y0) to (x1, y1) on screen. `seed` makes each sword its own. */
void draw_icy_plasma(SDL_Renderer *renderer, int x0, int y0, int x1, int y1, uint32_t seed, float time);

#endif /* BERNIE_DRAW_ICY_PLASMA_H */
