/*
 * game_bats.[ch] - The bats and the world: they fly their script, his blows and the fireball knock them out of the
 *   screen, and a touch shoves him.
 */
#ifndef BERNIE_GAME_BATS_H
#define BERNIE_GAME_BATS_H

#include "world/game.h"

/* Advances the bats (`middle`: his middle, `size`: his box size) and knocks out those his fist, the boomerang or the fireball hit. */
void game_update_bats(Game *game, Vec2 middle, Vec2 size);

/* An awake bat touching him shoves him away from it, like a penguin does. */
void game_shove_player_from_bats(Game *game);

#endif /* BERNIE_GAME_BATS_H */
