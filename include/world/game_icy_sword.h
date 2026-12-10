/*
 * game_icy_sword.[ch] - What the Icy Sword does to the world: a swing that reaches a creature freezes it for FREEZE_SECONDS (freeze.h)
 * instead of throwing it out of the screen: penguins and worms, bats, gulls, sealions and the worms that burst out of the floor.
 */
#ifndef BERNIE_GAME_ICY_SWORD_H
#define BERNIE_GAME_ICY_SWORD_H

#include "world/game.h"

/* The blade's active frames freeze every creature it reaches (a creature already frozen is not frozen again). Does nothing without the Icy Sword. */
void game_update_icy_sword(Game *game);

#endif /* BERNIE_GAME_ICY_SWORD_H */
