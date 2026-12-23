/*
 * game_hotsprings.[ch] - The Hot Springs as a whole: what runs each tick, and what shoves him.
 */
#ifndef BERNIE_GAME_HOTSPRINGS_H
#define BERNIE_GAME_HOTSPRINGS_H

#include "world/game.h"

void game_update_hotsprings(Game *game);
void game_shove_player_from_hotsprings(Game *game);

#endif /* BERNIE_GAME_HOTSPRINGS_H */
