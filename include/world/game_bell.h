/*
 * game_bell.[ch] - The Winter Staff and the world: the arm coming forward on a cast rings it (a tap, or a charged ring after a hold of BELL_CHARGE_TIME), the ring
 * spreads (bell_staff.h) and every creature meets its box as a fist (game_item_blow.h), and each ring pushes the wind back round him: a calm bubble (wind.h).
 */
#ifndef BERNIE_GAME_BELL_H
#define BERNIE_GAME_BELL_H

#include "world/game.h"

/* One tick. Put away (not in his hand) a ring that is still spreading goes on: it was rung. */
void game_update_bell(Game *game);

#endif /* BERNIE_GAME_BELL_H */
