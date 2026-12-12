/*
 * game_belts.[ch] - The Elf Workshop's conveyor belts and the world: every tick the belts keep their clocks (a switching one shudders to a halt and reverses),
 * and what stands on one is carried along: Bernie, the tin soldiers and the rolling toys. What a belt carries it carries under his own walking, so a belt
 * slows him or speeds him but never holds him (its pace is under his run).
 */
#ifndef BERNIE_GAME_BELTS_H
#define BERNIE_GAME_BELTS_H

#include "world/game.h"

void game_update_belts(Game *game);

#endif /* BERNIE_GAME_BELTS_H */
