/*
 * game_sealions.[ch] - The sealions and the world: they wake, charge and burst through the ice; what he strikes them with sets them back
 * (they are never gone for good); a charging one shoves him hard.
 */
#ifndef BERNIE_GAME_SEALIONS_H
#define BERNIE_GAME_SEALIONS_H

#include "world/game.h"

/* One tick of the sealions, their blows on the ice (a breach breaks its patch at once, so whatever stands on it falls) and what he strikes them with. */
void game_update_sealions(Game *game);

/* A charging sealion shoves him like a penguin does. */
void game_shove_player_from_sealions(Game *game);

#endif /* BERNIE_GAME_SEALIONS_H */
