/*
 * game_avalanche.[ch] - The giant snowballs and the world: they roll in from the right while he is in an avalanche zone (avalanche.h), crash through the skeletons they meet
 * (thrown away like any struck creature), and a ball that meets him throws him back. A blow does not stop one: he jumps it, or waits in the lee of a rock.
 */
#ifndef BERNIE_GAME_AVALANCHE_H
#define BERNIE_GAME_AVALANCHE_H

#include "world/game.h"

void game_update_avalanche(Game *game);
void game_shove_player_from_avalanche(Game *game);

#endif /* BERNIE_GAME_AVALANCHE_H */
