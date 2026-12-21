/*
 * game_catapults.[ch] - The Snow Fort's catapults and the world: they lob snowballs at him, a blow breaks one, the ball or its burst shoves him (the Holly Shield turns the ball).
 */
#ifndef BERNIE_GAME_CATAPULTS_H
#define BERNIE_GAME_CATAPULTS_H

#include "world/game.h"

void game_update_catapults(Game *game);
void game_shove_player_from_catapults(Game *game);

#endif /* BERNIE_GAME_CATAPULTS_H */
