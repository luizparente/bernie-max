/*
 * game_geysers.[ch] - The freezing geysers and the world: they bubble, erupt and subside on their own clocks (geyser.h); a column of water that catches him throws him back.
 */
#ifndef BERNIE_GAME_GEYSERS_H
#define BERNIE_GAME_GEYSERS_H

#include "world/game.h"

void game_update_geysers(Game *game);
void game_shove_player_from_geysers(Game *game);

#endif /* BERNIE_GAME_GEYSERS_H */
