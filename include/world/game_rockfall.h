/*
 * game_rockfall.[ch] - Abandoned Mine's falling rock and the world: stalactites, cave-ins and boulders run, and one that hangs, falls or rolls into him shoves him like a thorn.
 */
#ifndef BERNIE_GAME_ROCKFALL_H
#define BERNIE_GAME_ROCKFALL_H

#include "world/game.h"

void game_update_rockfall(Game *game);

void game_shove_player_from_rockfall(Game *game);

#endif /* BERNIE_GAME_ROCKFALL_H */
