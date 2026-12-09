/*
 * draw_map_beacon.[ch] - A pillar of golden light over a stage that is open and still to be played: a column
 * rising into the night from its marker, banded as it fades with height, a dithered halo round it, and motes of light
 * drifting up inside it. It tells the eye where the road leads next, from across the map. Read-only.
 */
#ifndef BERNIE_DRAW_MAP_BEACON_H
#define BERNIE_DRAW_MAP_BEACON_H

#include <SDL.h>

/* (x, y) is the middle of the marker's dot; `time` is the map's clock. */
void draw_map_beacon(SDL_Renderer *renderer, int x, int y, float time);

#endif /* BERNIE_DRAW_MAP_BEACON_H */
