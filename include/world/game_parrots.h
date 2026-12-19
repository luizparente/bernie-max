/*
 * game_parrots.[ch] - The Spectral Parrots and the world: they perch, squawk, dive at where he stood and flap back (parrot.h), every blow flings one, and one in its dive shoves him.
 */
#ifndef BERNIE_GAME_PARROTS_H
#define BERNIE_GAME_PARROTS_H

#include "world/game.h"

void game_update_parrots(Game *game);
void game_shove_player_from_parrots(Game *game);

#endif /* BERNIE_GAME_PARROTS_H */
