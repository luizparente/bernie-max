/*
 * game_kite_scouts.[ch] - The Kite Scouts and the world: they glide and drop snowball bombs (kite_scout.h), every blow flings one, and a scout or a falling bomb that touches him shoves him.
 */
#ifndef BERNIE_GAME_KITE_SCOUTS_H
#define BERNIE_GAME_KITE_SCOUTS_H

#include "world/game.h"

void game_update_kite_scouts(Game *game);
void game_shove_player_from_kite_scouts(Game *game);

#endif /* BERNIE_GAME_KITE_SCOUTS_H */
