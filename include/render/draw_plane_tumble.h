/*
 * draw_plane_tumble.[ch] - The red biplane while it is thrown out of the sky by a bird (see world/plane.h): the same shapes the nine tilts are painted
 * from (sprite_biplane.h), sampled through whatever angle the tumble has reached, with the same one pixel ink round the whole and between the parts, so
 * it is a clean picture at every angle (no atlas of rotated frames, no smeared rotation). The propeller is stopped and the wheel still: the engine is dead.
 */
#ifndef BERNIE_DRAW_PLANE_TUMBLE_H
#define BERNIE_DRAW_PLANE_TUMBLE_H

#include <SDL.h>

#define PLANE_TUMBLE_RADIUS 58  /* px from the plane's middle to the farthest pixel of it in any turn (the tail tip, the spinner, the wheel) and its outline */

/* Paints the plane with its middle at screen pixel (cx, cy), turned `degrees` counter-clockwise (nose up positive). */
void draw_plane_tumble(SDL_Renderer *renderer, int cx, int cy, float degrees);

#endif /* BERNIE_DRAW_PLANE_TUMBLE_H */
