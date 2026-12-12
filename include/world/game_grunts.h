/*
 * game_grunts.[ch] - The Gumdrop Grunts and the world: they amble, a somersault stomp flattens one and gives him a small bounce, every other
 * blow (fist, boomerang, fireball, the somersault's body) flings it away, and walking into one shoves him like a penguin does.
 */
#ifndef BERNIE_GAME_GRUNTS_H
#define BERNIE_GAME_GRUNTS_H

#include "world/game.h"

/* One tick of the grunts, and what he strikes them with. */
void game_update_grunts(Game *game);

/* A grunt walking into him shoves him like a penguin does. */
void game_shove_player_from_grunts(Game *game);

#endif /* BERNIE_GAME_GRUNTS_H */
