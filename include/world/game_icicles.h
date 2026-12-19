/*
 * game_icicles.[ch] - The icicle clusters and the world: they hang under the overhangs, tremble and drop as he passes (icicle.h), and one that falls on him throws him back.
 */
#ifndef BERNIE_GAME_ICICLES_H
#define BERNIE_GAME_ICICLES_H

#include "world/game.h"

void game_update_icicles(Game *game);
void game_shove_player_from_icicles(Game *game);

/* The same two for any field of icicles: the Icebound Wreck's hang under its yardarms and rails. */
void game_update_icicle_field(Game *game, IcicleField *field);
void game_shove_player_from_icicle_field(Game *game, const IcicleField *field);

#endif /* BERNIE_GAME_ICICLES_H */
