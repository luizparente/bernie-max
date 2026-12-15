/*
 * game_icicles.[ch] - The icicle clusters and the world: they hang under the overhangs, tremble and drop as he passes (icicle.h), and one that falls on him throws him back.
 */
#ifndef BERNIE_GAME_ICICLES_H
#define BERNIE_GAME_ICICLES_H

#include "world/game.h"

void game_update_icicles(Game *game);
void game_shove_player_from_icicles(Game *game);

#endif /* BERNIE_GAME_ICICLES_H */
