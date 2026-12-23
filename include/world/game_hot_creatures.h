/*
 * game_hot_creatures.[ch] - The springs' creatures as a rule: the Steam Macaques, the Kettle Wisps and the Geyser Toads move, take his blows and hers, and shove him.
 */
#ifndef BERNIE_GAME_HOT_CREATURES_H
#define BERNIE_GAME_HOT_CREATURES_H

#include "world/game.h"

void game_update_hot_creatures(Game *game);
/* A macaque, a wisp or its steam, a toad or its water: he is shoved away. */
void game_shove_player_from_hot_creatures(Game *game);

#endif /* BERNIE_GAME_HOT_CREATURES_H */
