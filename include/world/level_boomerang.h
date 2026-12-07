/*
 * level_boomerang.[ch] - Placing the golden boomerang: guaranteed, beside a
 *   snowman on a terrace, early in the level.
 */
#ifndef BERNIE_LEVEL_BOOMERANG_H
#define BERNIE_LEVEL_BOOMERANG_H

#include "world/levelgen.h"

/* Gives the level its boomerang: see force_terrace. */
void place_boomerang(Level *level, const LevelParams *p, uint32_t seed);

#endif /* BERNIE_LEVEL_BOOMERANG_H */
