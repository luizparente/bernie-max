/*
 * draw_map_walkers.[ch] - Little folk on the open roads of the world map: an elf (red hat, a coat of green, red or blue,
 * a parcel on the back for some), a penguin in a scarf or a reindeer with a red nose, by the road's `seed`, trots from one
 * end of a road to the other and back, stopping a moment at each end, a shadow under its feet. Read-only: the clock moves it.
 */
#ifndef BERNIE_DRAW_MAP_WALKERS_H
#define BERNIE_DRAW_MAP_WALKERS_H

#include <SDL.h>
#include <stdint.h>

/* The walker on the road from (ax, ay) to (bx, by), board and screen pixels alike (the middle of the road's ends). */
void draw_map_walker(SDL_Renderer *renderer, int ax, int ay, int bx, int by, float time, uint32_t seed);

#endif /* BERNIE_DRAW_MAP_WALKERS_H */
