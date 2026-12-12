/*
 * game_syrup.[ch] - The syrup in the village's pits, and falling into it.
 *
 * Wherever the floor is missing in a village level (a pit, a wide syrup field at Syrup Falls) there is syrup, its surface SYRUP_SURFACE_Y down
 * the screen. He falls in, sinks, and once his head is under the surface it is the same as any pit (game_fall.h): the countdown, then he drops in
 * again on firm ground, money kept, what was in his hand lost and put back on the bank beside the pit. The renderer paints the syrup in front of
 * him so he is seen to go under; the effects and the sound listen to `syrup_falls` and `syrup_x`.
 */
#ifndef BERNIE_GAME_SYRUP_H
#define BERNIE_GAME_SYRUP_H

#include <stdbool.h>

#include "world/game.h"

/* Is there syrup in this column: the floor is missing at the bottom of the map? */
bool syrup_in_column(const TileMap *map, int col);

/* Is he in a village and sunk into the syrup (his head under the surface, over a column of it)? */
bool game_in_syrup(const Game *game);

/* If he is, he falls: counts it (`syrup_falls`), notes where (`syrup_x`) and starts the fall. True if he did. */
bool game_fall_into_syrup(Game *game);

#endif /* BERNIE_GAME_SYRUP_H */
