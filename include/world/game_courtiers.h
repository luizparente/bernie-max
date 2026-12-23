/*
 * game_courtiers.[ch] - The Frost Courtiers and the world: they move, every blow strikes them, and touching one shoves him.
 */
#ifndef BERNIE_GAME_COURTIERS_H
#define BERNIE_GAME_COURTIERS_H

#include "world/game.h"

void game_update_courtiers(Game *game);
void game_shove_player_from_courtiers(Game *game);

#endif /* BERNIE_GAME_COURTIERS_H */
