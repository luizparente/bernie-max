/*
 * game_archers.[ch] - Bone Archers and the world: they draw and loose arrows (the wind bends them), and are thrown by every blow.
 */
#ifndef BERNIE_GAME_ARCHERS_H
#define BERNIE_GAME_ARCHERS_H

#include "world/game.h"

/* One tick of the archers: they move, and every blow Bernie and Claire strike with throws them. */
void game_update_archers(Game *game);

/* Touching one shoves him like a penguin. */
void game_shove_player_from_archers(Game *game);

#endif /* BERNIE_GAME_ARCHERS_H */
