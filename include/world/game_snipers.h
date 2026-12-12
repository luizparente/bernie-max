/*
 * game_snipers.[ch] - The Icing Snipers and the world: they watch him and lob icing, a blow throws one away spinning, icing that lands on him (or a patch he steps in)
 * halves his pace for STICKY_SECONDS, and walking into a soldier shoves him like a penguin does.
 */
#ifndef BERNIE_GAME_SNIPERS_H
#define BERNIE_GAME_SNIPERS_H

#include "world/game.h"

/* One tick of the snipers and their blobs, and what he strikes them with. */
void game_update_snipers(Game *game);

/* A soldier he walks into shoves him like a penguin does. */
void game_shove_player_from_snipers(Game *game);

#endif /* BERNIE_GAME_SNIPERS_H */
