/*
 * game_flight.[ch] - The rule of a level in the sky (Aurora Ridge): the plane flies instead of Bernie walking.
 *
 * In a sky level (LEVEL_THEME_SKY) there is no ground, so none of the walking rules apply and `game_update` hands the whole tick to
 * `game_update_flight`: the plane steers from the stick (plane.h), the scene flows by at its speed, and flying through the finish gate
 * ends the stage as the pole does (game_stage_clear.h): his hands come off the controls and the plane flies on to the right, out of the sky.
 *
 * Bernie sits in the cockpit with only his head out. His body is kept where the plane puts it (`game_flight_seat_player`), still, in his
 * standing pose, so everything that watches him (his blink, his tuft and scarf, the fireworks) follows the plane with no special case.
 * Carrying: what he holds stays in his hand, unused (the plane has no use for it; the next stage gets it back from Carry).
 */
#ifndef BERNIE_GAME_FLIGHT_H
#define BERNIE_GAME_FLIGHT_H

#include <stdbool.h>

#include "core/input.h"
#include "world/game.h"

/* True in a level of the sky (the plane is flying). */
bool game_flying(const Game *game);

/* Puts Bernie's body in the cockpit, still, facing right, snowless (nothing to scoop up there). */
void game_flight_seat_player(Game *game);

/* The sticks during the finish: none but forward, held. */
Input game_flight_finish_input(void);

/* One tick of a sky level. */
void game_update_flight(Game *game, const Input *input);

#endif /* BERNIE_GAME_FLIGHT_H */
