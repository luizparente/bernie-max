/*
 * game_wanderers.[ch] - Bone Wanderers and the world: they walk, rise from their heaps, and are thrown by every blow.
 */
#ifndef BERNIE_GAME_WANDERERS_H
#define BERNIE_GAME_WANDERERS_H

#include "world/game.h"

/* One tick of the wanderers: they move, and every blow Bernie and Claire strike with throws them. */
void game_update_wanderers(Game *game);

/* Touching one shoves him like a penguin. */
void game_shove_player_from_wanderers(Game *game);

#endif /* BERNIE_GAME_WANDERERS_H */
