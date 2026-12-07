/*
 * player_run.[ch] - Walking and running: acceleration, friction, the turn
 *   brake and the speed limits.
 */
#ifndef BERNIE_PLAYER_RUN_H
#define BERNIE_PLAYER_RUN_H

#include "player/player.h"

/* Punching never stops him: he can keep walking through a punch. */
void player_update_horizontal(Player *player, const Input *input, int dir);

#endif /* BERNIE_PLAYER_RUN_H */
