/*
 * draw_map_birds.[ch] - Gulls over the world map: three flocks of five in a V, each on its own lane high over the
 * sea and the island, beating their wings, crossing the screen from edge to edge in about a minute and a half and
 * coming round again, each bird throwing a faint shadow on the ground far below. Read-only: only the clock moves them.
 */
#ifndef BERNIE_DRAW_MAP_BIRDS_H
#define BERNIE_DRAW_MAP_BIRDS_H

#include <SDL.h>

void draw_map_birds(SDL_Renderer *renderer, int view_w, float time);

#endif /* BERNIE_DRAW_MAP_BIRDS_H */
