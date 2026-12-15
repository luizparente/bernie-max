/*
 * game_player.[ch] - Where Bernie is, for the rules in game_*.c that need it.
 */
#ifndef BERNIE_GAME_PLAYER_H
#define BERNIE_GAME_PLAYER_H

#include "world/game.h"

float game_player_center_x(const Game *game);

/* The height of his middle. */
float game_player_center_y(const Game *game);

#endif /* BERNIE_GAME_PLAYER_H */
