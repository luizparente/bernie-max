/*
 * draw_map_comet.[ch] - A shooting star that streaks across the map's night every few seconds, from a new place each
 * time, with a tail of fading light behind it and a flash where it goes out. Read-only: only the clock moves it.
 */
#ifndef BERNIE_DRAW_MAP_COMET_H
#define BERNIE_DRAW_MAP_COMET_H

#include <SDL.h>

void draw_map_comet(SDL_Renderer *renderer, int view_w, float time);

#endif /* BERNIE_DRAW_MAP_COMET_H */
