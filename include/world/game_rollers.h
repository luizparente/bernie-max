/*
 * game_rollers.[ch] - The rolling toys and the world: the chutes drop them while the screen is near, a blow of any kind (fist, boomerang, fireball, Yo-Yo, a
 * somersault's body or stomp) pops one, and one rolling into him shoves him like a penguin does.
 */
#ifndef BERNIE_GAME_ROLLERS_H
#define BERNIE_GAME_ROLLERS_H

#include "world/game.h"

void game_update_rollers(Game *game);
void game_shove_player_from_rollers(Game *game);

#endif /* BERNIE_GAME_ROLLERS_H */
