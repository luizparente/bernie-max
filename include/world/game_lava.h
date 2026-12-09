/*
 * game_lava.[ch] - The lava in the cave's pits, and falling into it.
 *
 * Wherever the floor is missing in a cave level there is a lake of lava, its surface LAVA_SURFACE_Y down the screen
 * (tuning.h). It is not a wall and has no body: he falls into it like into any pit, sinks, and once his head is under
 * the surface it is the same as a fall in the forest (game_fall.h): the countdown, then he drops in again on firm
 * ground, money kept, what was in his hand lost. The renderer paints the lake in front of him so he is seen to go
 * under; the effects and the sound listen to `lava_falls` and `lava_x`.
 */
#ifndef BERNIE_GAME_LAVA_H
#define BERNIE_GAME_LAVA_H

#include <stdbool.h>

#include "world/game.h"

/* Is there lava in this column: the floor is missing from the lava's surface to the bottom of the map? */
bool lava_in_column(const TileMap *map, int col);

/* Is he in a cave and sunk into the lava (his head under the surface, over a column of it)? */
bool game_in_lava(const Game *game);

/* If he is, he falls: counts it (`lava_falls`), notes where (`lava_x`) and starts the fall. True if he did. */
bool game_fall_into_lava(Game *game);

#endif /* BERNIE_GAME_LAVA_H */
