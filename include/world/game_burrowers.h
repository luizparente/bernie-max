/*
 * game_burrowers.[ch] - The worms in the floor and the world: they ambush him, his blows and the fireball make them
 *   recoil, and a touch shoves him.
 */
#ifndef BERNIE_GAME_BURROWERS_H
#define BERNIE_GAME_BURROWERS_H

#include "world/game.h"

/* Advances the burrowers (`feet`: his feet) and makes recoil those his fist, the boomerang or the fireball hit. */
void game_update_burrowers(Game *game, Vec2 feet);

/* A worm that is out and touching him shoves him away from it. */
void game_shove_player_from_burrowers(Game *game);

#endif /* BERNIE_GAME_BURROWERS_H */
