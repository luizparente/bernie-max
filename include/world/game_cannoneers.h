/*
 * game_cannoneers.[ch] - The Frozen Cannoneers and the world: they light a fuse and fire an arc of cannonball at him (cannoneer.h), bent by the list; a ball that hits him shoves him the way
 * it was flying, every blow staggers or flings the gunner, and touching one shoves him too.
 */
#ifndef BERNIE_GAME_CANNONEERS_H
#define BERNIE_GAME_CANNONEERS_H

#include "world/game.h"

void game_update_cannoneers(Game *game);
void game_shove_player_from_cannoneers(Game *game);

#endif /* BERNIE_GAME_CANNONEERS_H */
