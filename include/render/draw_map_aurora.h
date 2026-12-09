/*
 * draw_map_aurora.[ch] - The map's northern lights: the painted curtains (map_aurora.h) slid sideways in two layers
 * at different speeds and directions, each in strips that sway up and down, and breathing in brightness. Over the
 * sea and the island alike: the snow takes a faint wash of the colours. Read-only: only the clock moves it.
 */
#ifndef BERNIE_DRAW_MAP_AURORA_H
#define BERNIE_DRAW_MAP_AURORA_H

#include <SDL.h>

/* `aurora` is the texture of map_aurora_paint for `view_w`; `time` is the map's clock in seconds. */
void draw_map_aurora(SDL_Renderer *renderer, SDL_Texture *aurora, int view_w, float time);

#endif /* BERNIE_DRAW_MAP_AURORA_H */
