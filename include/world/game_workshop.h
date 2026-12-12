/*
 * game_workshop.[ch] - The Elf Workshop as a whole: every tick of its belts, machines, valves, rollers and creatures in their fixed order, the shoves they
 * give. The stage ends at the pole on the last belt like every stage that has no boss (game.h `has_goal`): the belt carries him to it.
 */
#ifndef BERNIE_GAME_WORKSHOP_H
#define BERNIE_GAME_WORKSHOP_H

#include "world/game.h"

/* One tick of everything the workshop adds (nothing outside it). */
void game_update_workshop(Game *game);

/* The shoves from everything of the workshop that touches him. */
void game_shove_player_from_workshop(Game *game);

#endif /* BERNIE_GAME_WORKSHOP_H */
