/*
 * game_movers.[ch] - The moving platforms and the world: right after he has moved (the map does not know them) the one he has come down onto,
 * or is standing on as it moves, takes him: his feet are put on its top, his fall ends, he is on the ground, and it carries him along as far as the walls let it. Jumping off it is
 * the same jump as from the floor.
 */
#ifndef BERNIE_GAME_MOVERS_H
#define BERNIE_GAME_MOVERS_H

#include "world/game.h"

void game_update_movers(Game *game);

#endif /* BERNIE_GAME_MOVERS_H */
