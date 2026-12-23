/*
 * game_sleigh_ride.[ch] - The ride and the last words: the sleigh over the sleeping world while they throw everyone's presents (any attack button; left alone he throws one now and then, and
 * Claire throws her own), away off the screen, "The End", the fade to black and the dedication. Everything here is in screen pixels.
 */
#ifndef BERNIE_GAME_SLEIGH_RIDE_H
#define BERNIE_GAME_SLEIGH_RIDE_H

#include "world/game.h"

/* From the cemetery to the sky: the level is left behind. */
void game_sleigh_ride_begin(Game *game);

void game_update_sleigh_ride(Game *game, const Input *input);

#endif /* BERNIE_GAME_SLEIGH_RIDE_H */
