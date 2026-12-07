/*
 * game_snowballs.[ch] - Snowballs: bursting on the boomerang and hurting
 *   Bernie.
 */
#ifndef BERNIE_GAME_SNOWBALLS_H
#define BERNIE_GAME_SNOWBALLS_H

#include "world/game.h"

/* A snowman's ball the boomerang meets bursts on it. */
void game_burst_snowballs_with_boomerang(Game *game);

/* A snowman's ball that reaches Bernie bursts on him and knocks him back. */
void game_hit_player_with_snowballs(Game *game);

#endif /* BERNIE_GAME_SNOWBALLS_H */
