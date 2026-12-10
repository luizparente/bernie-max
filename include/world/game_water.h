/*
 * game_water.[ch] - The water under the lake's ice, and falling into it.
 *
 * Wherever the floor is missing in a lake level (a thin patch that has broken) there is water, its surface
 * WATER_SURFACE_Y down the screen. He falls through the hole, sinks, and once his head is under the surface it is the same as any
 * pit (game_fall.h): the countdown, then he drops in again on firm ground, money kept, what was in his hand lost and put back on the
 * bank beside the hole. The renderer paints the water in front of him so he is seen to go under; the effects and the sound listen to
 * `water_falls` and `water_x`.
 */
#ifndef BERNIE_GAME_WATER_H
#define BERNIE_GAME_WATER_H

#include <stdbool.h>

#include "world/game.h"

/* Is there water in this column: the floor is missing at the bottom of the map? */
bool water_in_column(const TileMap *map, int col);

/* Is he in a lake and sunk into the water (his head under the surface, over a column of it)? */
bool game_in_water(const Game *game);

/* If he is, he falls: counts it (`water_falls`), notes where (`water_x`) and starts the fall. True if he did. */
bool game_fall_into_water(Game *game);

#endif /* BERNIE_GAME_WATER_H */
