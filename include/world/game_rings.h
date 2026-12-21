/*
 * game_rings.[ch] - The Golden Reins' lasso and the swing on a paddock ring: the rule between the lasso (fireball.h), the rings (ring.h) and his body.
 *
 * A lasso thrown with a ring ahead and above him is aimed at it (it climbs as it flies); when its middle comes within RING_HIT_RADIUS_PX of the ring it hooks: the lasso is gone, he hangs on the rope and the pendulum moves
 * him every tick (his own physics wait: Player.swinging). Jump lets go with the swing's speed and a hop, Down just drops him; a wall, a shove or a fall ends it too. Does nothing outside the stables.
 */
#ifndef BERNIE_GAME_RINGS_H
#define BERNIE_GAME_RINGS_H

#include "core/input.h"
#include "world/game.h"

void game_update_rings(Game *game, const Input *input);

#endif /* BERNIE_GAME_RINGS_H */
