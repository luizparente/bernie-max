/*
 * draw_propeller.[ch] - The biplane's propeller, seen from the side at its hub and TURNED WITH THE PLANE (the user, 2026-12-10: "it stays flat while
 *   the biplane's angle changes, which is not good"): a disc that is a thin ellipse across the plane's nose, so when the nose tips down the top of
 *   it leans forward and when it tips up the top leans back, by exactly the tilt of the sprite (plane_turn).
 *
 * It is always the blur of two blades (the user, 2026-12-10: the plane at the end of the lake has its propeller running "as if it is ready to take off"): a
 * translucent dithered disc, dense near the hub and thinning to the tips, a yellow warning ring at the tips, a bright rim, the red spinner showing through,
 * and one crisp blade that seems to swing slowly through the blur (the wagon-wheel look of a propeller on film). Shared by the parked plane at the end of
 * the lake (level) and the plane Bernie flies.
 */
#ifndef BERNIE_DRAW_PROPELLER_H
#define BERNIE_DRAW_PROPELLER_H

#include <SDL.h>

#define PROPELLER_REACH 11      /* a blade's length from the hub, px */

/* `hub_x`, `hub_y` the screen pixel the blades turn about; `time` seconds; `step` the plane's tilt (plane.h; nose up positive, 0 level). */
void draw_propeller(SDL_Renderer *renderer, int hub_x, int hub_y, float time, int step);

/* How far along the blade the crisp swinging blade reaches at `time`, in px (0 to PROPELLER_REACH): exposed for the tests. */
float propeller_blade_reach(float time);

#endif /* BERNIE_DRAW_PROPELLER_H */
