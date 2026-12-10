/*
 * level_floaters.[ch] - The lake's floating stones and presents: the only things in a lake level that are not flat ice.
 *
 * A frozen lake is flat (the user, 2026-12-10): the ground has no steps, no blocks and no rocks standing on it. What there is to climb
 * hangs above it, in clusters, and covers at most LAKE_FLOATER_MAX_PERCENT of the level's columns (aiming for
 * LAKE_FLOATER_TARGET_PERCENT). A cluster is a staircase of slabs laid side by side, each at most ONE tier higher than the one beside it
 * (the user, 2026-12-10: "some stones are too high... they can go higher, but there must be stones at lower levels first so Bernie can go up"),
 * always starting from tier 1, so every height has the steps under it; up to tier 4:
 *   tier 1: a slab of one row of stone with its top LAKE_TIER_ROWS above the ice (16 px of air under it: he ducks under, or jumps up),
 *   tier 2: a "big rock", two rows thick, 5..8 columns wide, its top two tiers higher still (air under it to walk through): where a
 *           sealion sleeps,
 *   tier 3, 4: a slab of one row, a tier above the one before.
 * Each step up is two tiles, a jump he can always make (level_limit_climb_rows). Presents are set among the stones of the thin slabs (never at
 * the ends, so a broken one leaves a gap he can jump, not a missing stair); the big rocks are stone all through, a sleeper's bed. A
 * cluster is sometimes just a row of presents and stones hung overhead (to bump, as in the forest). Thin ice counts as ice (half the lake is cracking ice: the stones float over it all the same); nothing is placed
 * near the spawn or the finish. Pure function of (map, seed): a stream of its own. No SDL.
 */
#ifndef BERNIE_LEVEL_FLOATERS_H
#define BERNIE_LEVEL_FLOATERS_H

#include <stdint.h>

#include "world/tilemap.h"

#define LAKE_TIER_ROWS 2        /* each tier is this many tiles above the one below (a jump: level_limit_climb_rows) */

/*
 * Hangs the clusters over the flat ice of `map` between columns `first_col` and `last_col`, in a stream of `seed`'s own, never covering more
 * than `max_percent` of the map's columns. Returns how many columns now have something floating over them.
 */
int lake_place_floaters(TileMap *map, uint32_t seed, int first_col, int last_col, int max_percent);

#endif /* BERNIE_LEVEL_FLOATERS_H */
