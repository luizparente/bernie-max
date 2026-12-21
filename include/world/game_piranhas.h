/*
 * game_piranhas.[ch] - The Icefang Piranhas and the world: they lurk in the water of the rapids, ripple, leap and splash (piranha.h), a blow on a leaping one flings it, and one that leaps into him shoves him.
 */
#ifndef BERNIE_GAME_PIRANHAS_H
#define BERNIE_GAME_PIRANHAS_H

#include "world/game.h"

void game_update_piranhas(Game *game);
void game_shove_player_from_piranhas(Game *game);

#endif /* BERNIE_GAME_PIRANHAS_H */
