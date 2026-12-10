/*
 * draw_map_gusts.[ch] - Gusts of wind sweeping across the map every few seconds: a band of long, thin streaks of blown snow that
 * races from the left to the right across the island, thickest in the middle of the gust and gone at its ends. Read-only (the clock).
 */
#ifndef BERNIE_DRAW_MAP_GUSTS_H
#define BERNIE_DRAW_MAP_GUSTS_H

#include <SDL.h>

void draw_map_gusts(SDL_Renderer *renderer, int view_w, float time);

#endif /* BERNIE_DRAW_MAP_GUSTS_H */
