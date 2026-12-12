/*
 * game_machines.[ch] - The workshop's machines and the world: the steam vents' and presses' clocks run, and standing in a jet or under a low plate
 * shoves him like a penguin does (no damage, the usual grace period).
 */
#ifndef BERNIE_GAME_MACHINES_H
#define BERNIE_GAME_MACHINES_H

#include "world/game.h"

void game_update_machines(Game *game);
void game_shove_player_from_machines(Game *game);

#endif /* BERNIE_GAME_MACHINES_H */
