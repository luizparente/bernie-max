/*
 * game_jumpers.[ch] - The Jack-in-the-Box Jumpers and the world: they ambush him when he comes near, a blow or a somersault on the HEAD knocks one out (the stomp
 * bounces him), the spring itself shoves him like a penguin does.
 */
#ifndef BERNIE_GAME_JUMPERS_H
#define BERNIE_GAME_JUMPERS_H

#include "world/game.h"

void game_update_jumpers(Game *game);
void game_shove_player_from_jumpers(Game *game);

#endif /* BERNIE_GAME_JUMPERS_H */
