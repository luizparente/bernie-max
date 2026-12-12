/*
 * level_village_sky.[ch] - The village's sky platforms (the user, 2026-12-11: "since we have bouncing springs, we can put some platforms higher up in the sky so that Bernie
 * has a place to go to up high... boxes or presents he can break for coins... put the candy shotgun up in one of those platforms instead of on the ground").
 *
 * Every spring that has the room gets a ledge over it: a red spring throws him SKY_PLATFORM_ROWS_UP tiles and a little more, so its ledge is HIGH; a green one throws him
 * SKY_PLATFORM_LOW_ROWS_UP and a little more, so its ledge is LOW. A ledge is a one-way waffle shelf (he rises through it and lands on it), 2 * SKY_PLATFORM_HALF_COLS + 1 tiles wide,
 * with presents on its outer tiles (some stacked; they break for coins) and the middle three clear to land in. Where the street is open and no ledge is near, a spring and a ledge
 * are added, so the sky is never empty for long (the user: "I was expecting to see more platforms at the top"). The Peppermint Pop Cannon's gift box waits on the ledge nearest
 * the underpass (a high one by preference). Placed from a stream of its own, after the springs, so nothing else moves.
 */
#ifndef BERNIE_LEVEL_VILLAGE_SKY_H
#define BERNIE_LEVEL_VILLAGE_SKY_H

#include <stdint.h>

#include "world/levelgen.h"

/* Builds the ledges over the level's springs (adding springs with ledges in the gaps) and puts the cannon's box on one. Returns how many ledges there are. */
int carve_village_sky(Level *level, uint32_t seed);

#endif /* BERNIE_LEVEL_VILLAGE_SKY_H */
