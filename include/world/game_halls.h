/*
 * game_halls.[ch] - The Snow Queen's Halls as a whole: one tick of its creatures, machines and rooms, and everything in it that shoves him. Nothing elsewhere.
 */
#ifndef BERNIE_GAME_HALLS_H
#define BERNIE_GAME_HALLS_H

#include "world/game.h"

void game_update_halls(Game *game);
void game_shove_player_from_halls(Game *game);

#endif /* BERNIE_GAME_HALLS_H */
