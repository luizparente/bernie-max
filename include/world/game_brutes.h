/*
 * game_brutes.[ch] - The Stable Hand Brutes and the world: they plod and swing their hooks (brute.h), every blow staggers one and the last flings it, and the body or the hook that touches him shoves him.
 */
#ifndef BERNIE_GAME_BRUTES_H
#define BERNIE_GAME_BRUTES_H

#include "world/game.h"

void game_update_brutes(Game *game);
void game_shove_player_from_brutes(Game *game);

#endif /* BERNIE_GAME_BRUTES_H */
