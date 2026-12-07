/*
 * game_penguins.[ch] - What the penguins and Bernie do to each other: thrown
 *   out of the screen, struck by snowballs and canes, shoving him away.
 */
#ifndef BERNIE_GAME_PENGUINS_H
#define BERNIE_GAME_PENGUINS_H

#include "world/game.h"

/* Penguins are thrown out of whatever the camera shows. */
void game_show_screen_to_penguins(Game *game);

/* Snowballs and thrown canes that reach a penguin throw it out of the screen. */
void game_strike_penguins_with_projectiles(Game *game);

/* A walking penguin that touches Bernie shoves him away from it. */
void game_shove_player_from_penguins(Game *game);

#endif /* BERNIE_GAME_PENGUINS_H */
