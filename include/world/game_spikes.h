/*
 * game_spikes.[ch] - The rock-candy spikes and the world: running into a cluster shoves him back (he jumps them).
 */
#ifndef BERNIE_GAME_SPIKES_H
#define BERNIE_GAME_SPIKES_H

#include "world/game.h"

void game_update_spikes(Game *game);
void game_shove_player_from_spikes(Game *game);

#endif /* BERNIE_GAME_SPIKES_H */
