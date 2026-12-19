/*
 * game_mine.[ch] - Abandoned Mine as a whole, one tick (nothing elsewhere): the light round him grows to the torch's size once the Miner's Torch is his (`MINE_LIGHT_GROW_PX_PER_S`, never at once), and
 * the torch is found the moment he holds it. More of the stage's rules (the cart, the cave-ins, the levers) are called from here as they are built.
 */
#ifndef BERNIE_GAME_MINE_H
#define BERNIE_GAME_MINE_H

#include "world/game.h"

void game_update_mine(Game *game);

#endif /* BERNIE_GAME_MINE_H */
