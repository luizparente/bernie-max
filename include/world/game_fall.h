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

/*
 * The same for a fall into the cave's lava at world x `x`: the Fire Lantern he held is put back on the nearest
 * bank of ground beside that pit (not where it was found), so it is easy to pick up again.
 */
void game_begin_lava_fall(Game *game, float x);

#endif /* BERNIE_GAME_FALL_H */
