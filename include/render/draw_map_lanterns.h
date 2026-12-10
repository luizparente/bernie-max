/*
 * draw_map_lanterns.[ch] - Paper sky lanterns that rise from the sea beside the island, warm dots that sway as they climb, swell
 * a little and fade out near the top, then start again from the water. Only over the sea: the island is `island_x` .. `island_x + width`.
 * Read-only (the clock).
 */
#ifndef BERNIE_DRAW_MAP_LANTERNS_H
#define BERNIE_DRAW_MAP_LANTERNS_H

#include <SDL.h>

void draw_map_lanterns(SDL_Renderer *renderer, int view_w, int island_x, int island_w, float time);

#endif /* BERNIE_DRAW_MAP_LANTERNS_H */
