/*
 * game_village_snowballs.[ch] - Snowballs and thrown canes against the village's creatures: like a punch, a snowball (or a cane) that reaches a Gumdrop Grunt flings it,
 * crumbles an Icing Sniper, takes one of a Candy Cane Crusher's two hits and clangs off the Cannon Tank's armour (or its open core), and is spent on it, as it is on a
 * penguin. (Reported 2026-12-11: "enemies are insensitive to snowballs".)
 */
#ifndef BERNIE_GAME_VILLAGE_SNOWBALLS_H
#define BERNIE_GAME_VILLAGE_SNOWBALLS_H

#include "world/game.h"

void game_strike_village_with_projectiles(Game *game);

#endif /* BERNIE_GAME_VILLAGE_SNOWBALLS_H */
