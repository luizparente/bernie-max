/*
 * game_ice_knights.[ch] - The Ice Knights and the world: they guard and charge (ice_knight.h), the first blow cracks a shield and the second flings the knight, and a knight that touches him shoves him.
 */
#ifndef BERNIE_GAME_ICE_KNIGHTS_H
#define BERNIE_GAME_ICE_KNIGHTS_H

#include "world/game.h"

void game_update_ice_knights(Game *game);
void game_shove_player_from_ice_knights(Game *game);

#endif /* BERNIE_GAME_ICE_KNIGHTS_H */
