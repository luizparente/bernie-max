/*
 * draw_map_dust.[ch] - The puffs of snow Bernie kicks up behind his feet while he walks on the world map: a few
 * little clouds that thin out and rise as they fall behind. Nothing while he stands. Read-only: they are drawn from where he
 * is and the way he faces, so there is nothing to remember.
 */
#ifndef BERNIE_DRAW_MAP_DUST_H
#define BERNIE_DRAW_MAP_DUST_H

#include <SDL.h>
#include <stdbool.h>

#include "world/worlds.h"

/* (x, y) is where his feet are, `heading` the way he walks, `walking` false when he stands (or hops). */
void draw_map_dust(SDL_Renderer *renderer, int x, int y, MapDir heading, bool walking, float time);

#endif /* BERNIE_DRAW_MAP_DUST_H */
