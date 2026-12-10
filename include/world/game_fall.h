/*
 * game_fall.[ch] - Falling into a pit: the safe ground, the landing spot and
 *   putting back what he held.
 */
#ifndef BERNIE_GAME_FALL_H
#define BERNIE_GAME_FALL_H

#include "world/game.h"

/* Remembers where he stands while that is firm ground all under his feet. */
void game_note_safe_ground(Game *game);

/*
 * Falling out of the world (a pit, the lava, the lake's water): he loses what he holds, and it is put back on the nearest floor to where he fell
 * (2026-12-10, the user: the rule for every item, not where it first appeared): the Fire Lantern, the golden boomerang, and a cane
 * (the Icy Sword or a candy cane, with the wear it had). Nothing in reach (ITEM_PIT_REACH_COLS): the lantern and boomerang where they
 * were taken from, a cane at the level's start.
 */
void game_begin_fall(Game *game);

/* The same for a fall at world x `x` that is not where his feet were (the lava's and the water's: where he sank). */
void game_begin_lava_fall(Game *game, float x);

#endif /* BERNIE_GAME_FALL_H */
