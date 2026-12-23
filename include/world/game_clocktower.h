/*
 * game_clocktower.[ch] - The Clocktower as a whole: its creatures and works, each a rule of its own; and midnight, when he reaches the bell. Does nothing outside the stage.
 */
#ifndef BERNIE_GAME_CLOCKTOWER_H
#define BERNIE_GAME_CLOCKTOWER_H

#include "world/game.h"

void game_update_clocktower(Game *game);
void game_shove_player_from_clocktower(Game *game);

#endif /* BERNIE_GAME_CLOCKTOWER_H */
