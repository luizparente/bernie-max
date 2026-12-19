/*
 * game_gremlins.[ch] - The Coal Gremlins and the world: they patrol, and every blow flings one away.
 */
#ifndef BERNIE_GAME_GREMLINS_H
#define BERNIE_GAME_GREMLINS_H

#include "world/game.h"

/* One tick of the gremlins, and what he strikes them with. */
void game_update_gremlins(Game *game);

/* A gremlin walking into him shoves him like a penguin does. */
void game_shove_player_from_gremlins(Game *game);

#endif /* BERNIE_GAME_GREMLINS_H */
