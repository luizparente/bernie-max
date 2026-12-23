/*
 * game_chamber.[ch] - The secret chamber: he finds Santa in his cage, they talk, the cage is struck and the Witch comes; after the fight the cage is broken, Santa runs for his elves and
 * the secret passage opens.
 */
#ifndef BERNIE_GAME_CHAMBER_H
#define BERNIE_GAME_CHAMBER_H

#include "world/game.h"

void game_update_chamber(Game *game, const Input *input);

/* Where the cage is struck. */
Rect game_cage_rect(const Game *game);

#endif /* BERNIE_GAME_CHAMBER_H */
