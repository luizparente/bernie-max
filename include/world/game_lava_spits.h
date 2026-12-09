/*
 * game_lava_spits.[ch] - The fire the lakes throw up, and the world: a lake on screen throws one now and then, and one
 *   that touches him shoves him.
 */
#ifndef BERNIE_GAME_LAVA_SPITS_H
#define BERNIE_GAME_LAVA_SPITS_H

#include "world/game.h"

/* Throws a new one from a random lake in view (a cave only) and moves them all. */
void game_update_lava_spits(Game *game);

/* A spit touching him shoves him away from it. */
void game_shove_player_from_lava_spits(Game *game);

#endif /* BERNIE_GAME_LAVA_SPITS_H */
