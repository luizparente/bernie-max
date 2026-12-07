/*
 * game_coins.[ch] - Coins thrown from presents he breaks.
 */
#ifndef BERNIE_GAME_COINS_H
#define BERNIE_GAME_COINS_H

#include "world/game.h"

/* Every present that broke this tick throws out its coins. */
void game_drop_coins_from_presents(Game *game);

#endif /* BERNIE_GAME_COINS_H */
