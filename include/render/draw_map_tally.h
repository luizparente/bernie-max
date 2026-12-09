/*
 * draw_map_tally.[ch] - How far he has got, in the top-left corner of the world map, facing the money counter in the
 * other: a gold star in a little plaque and "3/20", the stages cleared out of all of them. The star glints now and
 * then. Read-only.
 */
#ifndef BERNIE_DRAW_MAP_TALLY_H
#define BERNIE_DRAW_MAP_TALLY_H

#include <SDL.h>

#include "ui/worldmap.h"

void draw_map_tally(SDL_Renderer *renderer, const WorldMap *map, float time);

#endif /* BERNIE_DRAW_MAP_TALLY_H */
