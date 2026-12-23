/*
 * game_hot_hazards.[ch] - The springs' hazards as a rule: the geysers, the vent grates, the falling snowmelt and the rows of volcanic rock.
 */
#ifndef BERNIE_GAME_HOT_HAZARDS_H
#define BERNIE_GAME_HOT_HAZARDS_H

#include "world/game.h"

void game_update_hot_hazards(Game *game);
void game_shove_player_from_hot_hazards(Game *game);

#endif /* BERNIE_GAME_HOT_HAZARDS_H */
