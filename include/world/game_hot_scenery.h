/*
 * game_hot_scenery.[ch] - The springs' interactive scenery: the lever boxes, the bamboo gate, the steam curtain, the floating bun coins and charms, and the steam that parts at the lookout.
 */
#ifndef BERNIE_GAME_HOT_SCENERY_H
#define BERNIE_GAME_HOT_SCENERY_H

#include "world/game.h"

void game_update_hot_scenery(Game *game);
/* Opens a barrier: its tiles stop being solid once it has moved out of the way. */
void hot_barrier_open(Hotsprings *hot, HotBarrier *barrier);

#endif /* BERNIE_GAME_HOT_SCENERY_H */
