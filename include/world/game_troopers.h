/*
 * game_troopers.[ch] - The Frost Penguin Troopers and the world: they march, lean, slide and stop dizzy (trooper.h), every blow flings one, and one that marches, leans or slides into him shoves him.
 */
#ifndef BERNIE_GAME_TROOPERS_H
#define BERNIE_GAME_TROOPERS_H

#include "world/game.h"

void game_update_troopers(Game *game);
void game_shove_player_from_troopers(Game *game);

#endif /* BERNIE_GAME_TROOPERS_H */
