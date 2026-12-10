/*
 * icy_sword.[ch] - The Icy Sword, the special item of Glimmer Lake.
 *
 * It is a candy cane's sword with one difference of kind (see ICY_SWORD_HITS in tuning.h): it is a Cane in the ice whose `hits_left` is
 * ICY_SWORD_HITS, so picking it up, swapping it, putting it back, carrying it over the map and the pause menu all work as for any cane, with
 * nothing to add to them. In his hand it never wears, cannot be thrown, still smashes presents, and what it strikes is frozen (game_icy_sword.h).
 * One lies in every lake level on flat open ground, between ICY_SWORD_FIRST_SHARE and ICY_SWORD_LAST_SHARE of the way through,
 * where he is sure to see it. No SDL.
 */
#ifndef BERNIE_ICY_SWORD_H
#define BERNIE_ICY_SWORD_H

#include <stdbool.h>
#include <stdint.h>

#include "items/candycane.h"
#include "world/tilemap.h"

/* Is this cane (or the `hits_left` of one) the Icy Sword? */
bool cane_is_icy(const Cane *cane);

/*
 * Sticks the Icy Sword in the floor at the first good place between columns `first_col` and `last_col` (flat, ice or snow, three columns
 * wide, open air above, never thin ice), from `seed` (a stream of its own): the middle of the stretch is tried first. Returns whether one was planted.
 */
bool icy_sword_place(CaneField *canes, const TileMap *map, uint32_t seed, int first_col, int last_col);

#endif /* BERNIE_ICY_SWORD_H */
