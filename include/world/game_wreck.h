/*
 * game_wreck.[ch] - The Icebound Wreck as a whole: its rolling cargo, creatures, icicles, bells and cages, in the one order (nothing outside the wreck). The list's clock runs
 * on their own (game_listing.h): they act on him before he moves.
 */
#ifndef BERNIE_GAME_WRECK_H
#define BERNIE_GAME_WRECK_H

#include "world/game.h"

void game_update_wreck(Game *game);
void game_shove_player_from_wreck(Game *game);

#endif /* BERNIE_GAME_WRECK_H */
