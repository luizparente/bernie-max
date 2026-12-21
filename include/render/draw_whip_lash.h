/*
 * draw_whip_lash.[ch] - The Whip's lash: a braided leather line from one point to another, a wave running along it that dies away as it comes taut (a lash cracking out), thick at the handle and a single pixel at the tip, with
 * a red popper on the end when asked. One painter for the flying lash and for the taut one he hangs from, so the two are the same leather.
 */
#ifndef BERNIE_DRAW_WHIP_LASH_H
#define BERNIE_DRAW_WHIP_LASH_H

#include <SDL.h>
#include <stdbool.h>

/* From (x0, y0) (the handle) to (x1, y1) (the tip), screen pixels. `amp` is how far the wave swings out sideways (px), `phase` where it is along the lash (radians). */
void draw_whip_lash(SDL_Renderer *renderer, int x0, int y0, int x1, int y1, float amp, float phase, bool popper);

/* The crack: a white-hot star where a lash snaps taut or bites, `size` 1..3. */
void draw_whip_crack(SDL_Renderer *renderer, int x, int y, int size);

#endif /* BERNIE_DRAW_WHIP_LASH_H */
