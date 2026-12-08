/*
 * draw_transition.[ch] - The fade between two rooms of the house: the picture going to black and coming
 *   back the way an 8-bit machine did it, in a few dithered steps (a 4x4 Bayer pattern of black pixels
 *   thickening), never a smooth blend.
 */
#ifndef BERNIE_DRAW_TRANSITION_H
#define BERNIE_DRAW_TRANSITION_H

#include <SDL.h>

/* Number of steps from clear to black. */
#define TRANSITION_STEPS 8

/* Black over the picture, `darkness` 0 (none) .. 1 (all), rounded to one of TRANSITION_STEPS steps. Drawn last. */
void draw_transition(SDL_Renderer *renderer, int view_w, float darkness);

#endif /* BERNIE_DRAW_TRANSITION_H */
