/*
 * game_lake_snowballs.[ch] - Snowballs and thrown canes against Glimmer Lake's creatures: a ball that touches one bursts and strikes it exactly like a fist: a gull is knocked out of the sky, a sealion is stunned.
 * Without this rule they flew straight through them (found by `make checks`, 2026-12-21).
 */
#ifndef BERNIE_GAME_LAKE_SNOWBALLS_H
#define BERNIE_GAME_LAKE_SNOWBALLS_H

#include "world/game.h"

void game_strike_lake_with_projectiles(Game *game);

#endif /* BERNIE_GAME_LAKE_SNOWBALLS_H */
