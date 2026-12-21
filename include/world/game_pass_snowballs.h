/*
 * game_pass_snowballs.[ch] - Snowballs and thrown canes against Blizzard Pass's creatures: a ball that touches one bursts and strikes it exactly like a fist: a skeleton falls into its heap (the ball flies over one already down).
 * Without this rule they flew straight through them (found by `make checks`, 2026-12-21). Does nothing outside that stage.
 */
#ifndef BERNIE_GAME_PASS_SNOWBALLS_H
#define BERNIE_GAME_PASS_SNOWBALLS_H

#include "world/game.h"

void game_strike_pass_with_projectiles(Game *game);

#endif /* BERNIE_GAME_PASS_SNOWBALLS_H */
