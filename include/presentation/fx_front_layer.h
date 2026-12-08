/*
 * fx_front_layer.[ch] - Whether what stands in front of Bernie in a room is in front of him now.
 *
 * The staircase's banisters (ROOM_FRONT pieces) must go over him while he climbs, but behind him while he
 * walks the floor under and in front of the stairs. So the layer is over him while he is up on the steps (Player.on_steps:
 * he last landed on a one-way tile, and it stays so in the air after he jumps off a step) and behind him once he lands on
 * the floor; a jump on the floor does not flip it.
 */
#ifndef BERNIE_FX_FRONT_LAYER_H
#define BERNIE_FX_FRONT_LAYER_H

#include "presentation/fx.h"

/* Sets fx->front_over_him from whether he is up on the steps (a new room's player starts on its floor: behind him). */
void fx_observe_front_layer(Fx *fx, const Game *game);

#endif /* BERNIE_FX_FRONT_LAYER_H */
