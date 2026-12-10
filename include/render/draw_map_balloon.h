/*
 * draw_map_balloon.[ch] - A striped hot-air balloon that drifts slowly across the map's sky, bobbing on the air, its basket swinging
 * under it and its burner flaring now and then. Read-only: only the clock moves it; it takes `PERIOD` seconds to cross.
 */
#ifndef BERNIE_DRAW_MAP_BALLOON_H
#define BERNIE_DRAW_MAP_BALLOON_H

#include <SDL.h>

void draw_map_balloon(SDL_Renderer *renderer, int view_w, float time);

#endif /* BERNIE_DRAW_MAP_BALLOON_H */
