/*
 * game_crows.[ch] - The Horseshoe Crows and the world: they perch, ruffle, fly and drop their horseshoes (crow.h), every blow flings one, and a crow or a falling horseshoe that touches him shoves him.
 */
#ifndef BERNIE_GAME_CROWS_H
#define BERNIE_GAME_CROWS_H

#include "world/game.h"

void game_update_crows(Game *game);
void game_shove_player_from_crows(Game *game);

#endif /* BERNIE_GAME_CROWS_H */
