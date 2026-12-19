/*
 * game_quake.[ch] - The earthquake and the people it shakes (see quake.h). Each tick, before anything moves: the clock runs; while it rages the floor throws him (and Claire) sideways by
 * QUAKE_PUSH_PX times the heave (the push the wind uses: his own run is 100, so holding a direction no longer settles it), and each heave bounces whoever stands on the ground a few pixels
 * up. Climbing is not shaken loose. Only Abandoned Mine has quakes (the clock is set in game.c); a stage without them is untouched.
 */
#ifndef BERNIE_GAME_QUAKE_H
#define BERNIE_GAME_QUAKE_H

#include "world/game.h"

void game_update_quake(Game *game);

#endif /* BERNIE_GAME_QUAKE_H */
