/*
 * game_fall.[ch] - Falling into a pit: the safe ground, the landing spot and
 *   putting back the cane he held.
 */
#ifndef BERNIE_GAME_FALL_H
#define BERNIE_GAME_FALL_H

#include "world/game.h"

/* Remembers where he stands while that is firm ground all under his feet. */
void game_note_safe_ground(Game *game);

/*
 * Falling out of the world (a pit, the lava, the lake's water): the item in his hand stays his and he drops back in with it (2026-12-29, the user:
 * what he has found is always his; until then it was put back on the ground). A candy cane goes back in the ground, as below.
 */
void game_begin_fall(Game *game);

/* The same for a fall at world x `x` that is not where his feet were (the lava's and the water's: where he sank). */
void game_begin_lava_fall(Game *game, float x);

/*
 * Sticks the candy cane in his hand, if he holds one, in the nearest floor to world x `x`, with the wear it had, or at the level's start when there is
 * none in reach (ITEM_PIT_REACH_COLS). It is still in his hand too: whoever calls empties it.
 */
void game_put_cane_back(Game *game, float x);

#endif /* BERNIE_GAME_FALL_H */
