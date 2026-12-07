/*
 * game_fall.[ch] - Falling into a pit: the safe ground, the landing spot and
 *   putting the boomerang back.
 */
#ifndef BERNIE_GAME_FALL_H
#define BERNIE_GAME_FALL_H

#include "world/game.h"

/* Remembers where he stands while that is firm ground all under his feet. */
void game_note_safe_ground(Game *game);

void game_begin_fall(Game *game);

#endif /* BERNIE_GAME_FALL_H */
