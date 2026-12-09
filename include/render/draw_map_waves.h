/*
 * draw_map_waves.[ch] - The map's sea alive: the glints that blink on open water, and long, pale wave crests that
 * drift to and fro, each with a shadow under it. Both sit where map_land.h found open water for its sparkles.
 */
#ifndef BERNIE_DRAW_MAP_WAVES_H
#define BERNIE_DRAW_MAP_WAVES_H

#include <SDL.h>

#include "render/map_land.h"

void draw_map_waves(SDL_Renderer *renderer, const MapSparkle sparkles[MAP_SEA_SPARKLES], float time);

#endif /* BERNIE_DRAW_MAP_WAVES_H */
