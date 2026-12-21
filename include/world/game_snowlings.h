/*
 * game_snowlings.[ch] - The Bucket-Helm Snowlings and the world: they march and jab (snowling.h), every blow flings one, and one that touches him (or its spoon) shoves him.
 */
#ifndef BERNIE_GAME_SNOWLINGS_H
#define BERNIE_GAME_SNOWLINGS_H

#include "world/game.h"

void game_update_snowlings(Game *game);
void game_shove_player_from_snowlings(Game *game);

#endif /* BERNIE_GAME_SNOWLINGS_H */
