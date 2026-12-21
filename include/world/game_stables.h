/*
 * game_stables.[ch] - Reindeer Stables as a whole: the creatures' rules run in a fixed order here (game.c calls this once, and the shove once; both do nothing outside the stables).
 */
#ifndef BERNIE_GAME_STABLES_H
#define BERNIE_GAME_STABLES_H

#include "world/game.h"

void game_update_stables(Game *game);
void game_shove_player_from_stables(Game *game);

#endif /* BERNIE_GAME_STABLES_H */
