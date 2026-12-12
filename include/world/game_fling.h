/*
 * game_fling.[ch] - What is on screen, for the creatures a blow sends flying (npc/fling.h): a flung creature is not gone until it is out of it.
 */
#ifndef BERNIE_GAME_FLING_H
#define BERNIE_GAME_FLING_H

#include "npc/fling.h"
#include "world/game.h"

/* The camera's stretch of the world and the level's height, as the fields of the creatures that can be flung keep them. */
FlingScreen game_fling_screen(const Game *game);

#endif /* BERNIE_GAME_FLING_H */
