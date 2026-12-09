/*
 * draw_map_sea_life.[ch] - Things that live in the sea of the world map, at the spots map_land chose (a wide screen
 * has room for them; a narrow one has none), in turn: a whale that surfaces, spouts and dives with a flick of its tail, a
 * penguin riding a drifting floe, a dolphin leaping in an arc, a polar bear pacing its floe; each with rings of ripples
 * spreading round it. Read-only: only the clock moves them.
 */
#ifndef BERNIE_DRAW_MAP_SEA_LIFE_H
#define BERNIE_DRAW_MAP_SEA_LIFE_H

#include <SDL.h>

#include "render/map_land.h"

void draw_map_sea_life(SDL_Renderer *renderer, const MapSeaSpot spots[MAP_SEA_SPOTS], float time);

#endif /* BERNIE_DRAW_MAP_SEA_LIFE_H */
