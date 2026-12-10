/*
 * draw_plane_trim.[ch] - The two small animated touches painted over the biplane's sprite, shared by the plane Bernie flies (draw_flight.h) and the one
 *   parked at the end of Glimmer Lake (draw_biplane.h) so that it is one and the same aeroplane in both stages (the user, 2026-12-10: "use the same
 *   airplane sprite at the end of the previous stage, for consistency"): the hub of the wheel with its two turning dots, and the pale gleam that
 *   slides across the gold cowling every few seconds. Both follow the plane's tilt.
 */
#ifndef BERNIE_DRAW_PLANE_TRIM_H
#define BERNIE_DRAW_PLANE_TRIM_H

#include <SDL.h>

/* `mx`, `my` the screen pixel of the plane's middle (the sprite's anchor); `step` its tilt (plane.h); `time` seconds; `wheel_turns` how far the wheel has turned. */
void draw_plane_trim(SDL_Renderer *renderer, int step, int mx, int my, float time, float wheel_turns);

#endif /* BERNIE_DRAW_PLANE_TRIM_H */
