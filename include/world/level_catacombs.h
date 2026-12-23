/*
 * level_catacombs.[ch] - The Secret Catacombs under the Snow Queen's Halls: a walk in the dark (the generator's pits, steps, bricks and low bars on old stone; a torch now and then, a skull, a
 * few heaps of bones that get up) ending in the secret chamber: torches on its walls, a few skulls, Santa's cage, and the wall the secret passage opens in.
 */
#ifndef BERNIE_LEVEL_CATACOMBS_H
#define BERNIE_LEVEL_CATACOMBS_H

#include <stdint.h>

#include "world/levelgen.h"

/* Dresses the finished floor of `level` (catacombs theme). */
void carve_catacombs(Level *level, const LevelParams *p, uint32_t seed);

#endif /* BERNIE_LEVEL_CATACOMBS_H */
