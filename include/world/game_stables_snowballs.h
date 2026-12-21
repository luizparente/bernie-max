/*
 * game_stables_snowballs.[ch] - Snowballs and thrown canes against Reindeer Stables' creatures: a ball that touches a scarecrow, a crow or a brute bursts and strikes it exactly like a fist
 * (a scarecrow or crow is flung on the penguin's arc, a brute takes a blow of its three). Without this rule they flew straight through them (the user, 2026-12-20: "snowballs are passing right
 * through the enemies and is not killing them"). Does nothing outside the stables.
 */
#ifndef BERNIE_GAME_STABLES_SNOWBALLS_H
#define BERNIE_GAME_STABLES_SNOWBALLS_H

#include "world/game.h"

void game_strike_stables_with_projectiles(Game *game);

#endif /* BERNIE_GAME_STABLES_SNOWBALLS_H */
