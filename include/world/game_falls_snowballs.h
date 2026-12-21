/*
 * game_falls_snowballs.[ch] - Snowballs and thrown canes against Arctic Falls' creatures: a ball that touches one bursts and strikes it exactly like a fist: a trooper or a leaping piranha is flung, a walrus takes one of its two blows.
 * Without this rule they flew straight through them (found by `make checks`, 2026-12-21). Does nothing outside that stage.
 */
#ifndef BERNIE_GAME_FALLS_SNOWBALLS_H
#define BERNIE_GAME_FALLS_SNOWBALLS_H

#include "world/game.h"

void game_strike_falls_with_projectiles(Game *game);

#endif /* BERNIE_GAME_FALLS_SNOWBALLS_H */
