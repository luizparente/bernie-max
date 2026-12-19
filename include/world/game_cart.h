/*
 * game_cart.[ch] - Abandoned Mine's Rail Run: from the end of the boarding platform to the bay where the Miner's Torch hangs he rides a runaway minecart. It is not a vehicle with a state of its own: while he
 * stands between those two columns (and is not down) his controls are replaced by Right held and Left let go, and his pace is MINE_CART_SPEED_SCALE times his run; everything else is as ever (he jumps the
 * gaps and the blocks, ducks under the low beams, strikes what comes). Fall and he is put back on the track and rides on (the ride is a fact of where he is). The cart stops at the bay: past it he walks.
 * The forks of the run are an upper trestle over the lower lane and a lever that closes the lower lane's gate (game_levers.h).
 */
#ifndef BERNIE_GAME_CART_H
#define BERNIE_GAME_CART_H

#include <stdbool.h>

#include "core/input.h"
#include "world/game.h"

/* Is he in the cart now (between the board's end and the bay, standing, not down)? */
bool game_cart_riding(const Game *game);

/* Is his sister in a cart of her own on the same run (her middle between the board's end and the bay)? She boards it as she reaches it, so the two ride one behind the other (the user, 2026-12-18: "both Bernie and Claire must get on the mine wagon"); her CPU runs right, jumping what is in the way, at the same pace as his. */
bool game_cart_claire_riding(const Game *game);

/* `input` as the cart makes it: Right held, Left let go, everything else his. */
Input game_cart_input(const Input *input);

/* Sets his pace for this tick (MINE_CART_SPEED_SCALE while he rides, 0 = his own otherwise); hers is set in game_claire.c from game_cart_claire_riding. */
void game_cart_set_pace(Game *game);

#endif /* BERNIE_GAME_CART_H */
