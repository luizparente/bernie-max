/*
 * game_scuttlers.[ch] - The Barnacle Scuttlers and the world: they scuttle along the deck and slide with its list (scuttler.h), every blow flings one, and one that touches him shoves him.
 */
#ifndef BERNIE_GAME_SCUTTLERS_H
#define BERNIE_GAME_SCUTTLERS_H

#include "world/game.h"

void game_update_scuttlers(Game *game);
void game_shove_player_from_scuttlers(Game *game);

#endif /* BERNIE_GAME_SCUTTLERS_H */
