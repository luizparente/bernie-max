/*
 * game_golems.[ch] - The Stone Golems and the world: they plod, pulse and slam; a blow tells only while the cracks pulse.
 */
#ifndef BERNIE_GAME_GOLEMS_H
#define BERNIE_GAME_GOLEMS_H

#include "world/game.h"

/* One tick of the golems, and what he strikes them with. */
void game_update_golems(Game *game);

/* Touching a golem, or standing on the ground in the wave of its slam, shoves him. */
void game_shove_player_from_golems(Game *game);

#endif /* BERNIE_GAME_GOLEMS_H */
