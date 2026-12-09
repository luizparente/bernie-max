/*
 * draw_map_cloud_shadows.[ch] - The shadows of clouds drifting slowly over the sea and the island of the world map,
 * under everything that stands on it: dark blue ovals, flat, with an edge broken into a checkerboard instead of
 * a soft fade (no blurring, ever). Read-only: only the clock moves them.
 */
#ifndef BERNIE_DRAW_MAP_CLOUD_SHADOWS_H
#define BERNIE_DRAW_MAP_CLOUD_SHADOWS_H

#include <SDL.h>

void draw_map_cloud_shadows(SDL_Renderer *renderer, int view_w, float time);

#endif /* BERNIE_DRAW_MAP_CLOUD_SHADOWS_H */
