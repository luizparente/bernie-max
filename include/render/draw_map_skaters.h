/*
 * draw_map_skaters.[ch] - Two skaters on the frozen lake of the world map (MAP_LAKE_*): an elf and a penguin gliding
 * round it in figures of eight, a line of scratches left in the ice behind each that fades, one leg lifted
 * in each stride. Read-only: a position is a function of the clock, so the trail is too.
 */
#ifndef BERNIE_DRAW_MAP_SKATERS_H
#define BERNIE_DRAW_MAP_SKATERS_H

#include <SDL.h>

/* `offset_x` is where the board starts on the screen. */
void draw_map_skaters(SDL_Renderer *renderer, int offset_x, float time);

#endif /* BERNIE_DRAW_MAP_SKATERS_H */
