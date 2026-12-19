/*
 * game_barrels.[ch] - The rolling cargo and the world: casks, cannonballs and crates come down the listing deck (barrel.h), every blow smashes one, and one that rolls into him shoves him
 * the way it is going.
 */
#ifndef BERNIE_GAME_BARRELS_H
#define BERNIE_GAME_BARRELS_H

#include "world/game.h"

void game_update_barrels(Game *game);
void game_shove_player_from_barrels(Game *game);

#endif /* BERNIE_GAME_BARRELS_H */
