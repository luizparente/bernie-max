/*
 * game_falls.[ch] - Arctic Falls as a whole: its creatures (the Frost Penguin Troopers, Icefang Piranhas and Walrus Bruisers), its hazards (the geysers, the falling
 * ice) and the seals' cages, each a rule of its own in game_troopers.h .. game_geysers.h; this only sequences them, and does nothing outside the stage.
 */
#ifndef BERNIE_GAME_FALLS_H
#define BERNIE_GAME_FALLS_H

#include "world/game.h"

void game_update_falls(Game *game);
void game_shove_player_from_falls(Game *game);

#endif /* BERNIE_GAME_FALLS_H */
