/*
 * game_fort.[ch] - The Snow Fort as a whole: its creatures, in the one order (nothing outside the fort).
 */
#ifndef BERNIE_GAME_FORT_H
#define BERNIE_GAME_FORT_H

#include "world/game.h"

void game_update_fort(Game *game);
void game_shove_player_from_fort(Game *game);

/* His snowballs and thrown canes hurt the fort's creatures like any other blow (the user, 2026-12-20: "you again forgot to make snowballs hurt enemies"): the ball that hits one bursts on it. */
void game_strike_fort_with_projectiles(Game *game);

#endif /* BERNIE_GAME_FORT_H */
