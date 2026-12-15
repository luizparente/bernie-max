/*
 * game_swordsmen.[ch] - Bone Swordsmen and the world: they advance, raise the sword and lunge, and are thrown by every blow.
 */
#ifndef BERNIE_GAME_SWORDSMEN_H
#define BERNIE_GAME_SWORDSMEN_H

#include "world/game.h"

/* One tick of the swordsmen: they move, and every blow Bernie and Claire strike with throws them. */
void game_update_swordsmen(Game *game);

/* Touching one shoves him like a penguin. */
void game_shove_player_from_swordsmen(Game *game);

#endif /* BERNIE_GAME_SWORDSMEN_H */
