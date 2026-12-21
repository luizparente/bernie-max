/*
 * game_scarecrows.[ch] - The Straw Scarecrows and the world: they shuffle and lunge (scarecrow.h), every blow flings one, and the body or the fork that touches him shoves him.
 */
#ifndef BERNIE_GAME_SCARECROWS_H
#define BERNIE_GAME_SCARECROWS_H

#include "world/game.h"

void game_update_scarecrows(Game *game);
void game_shove_player_from_scarecrows(Game *game);

#endif /* BERNIE_GAME_SCARECROWS_H */
