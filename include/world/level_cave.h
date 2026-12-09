/*
 * level_cave.[ch] - What makes a level a cave: the roof of rock over all of it.
 *
 * A cave level is laid out by the same generator as the forest (flat ground and a hazard after another, pits
 * among them: the cave's pits are full of lava, see game_lava.h), but it has no terraces, snow, pines,
 * candy canes or snowmen. Its own things are placed here, each from a stream of its own, so none of them moves
 * another: the Fire Lantern, the worms, the bats hanging from the roof and the worms that burst from the ground.
 * The roof comes last, because the placers look for ground by searching down a column from the top.
 */
#ifndef BERNIE_LEVEL_CAVE_H
#define BERNIE_LEVEL_CAVE_H

#include "world/levelgen.h"

/* Turns the laid-out `level` into a cave. */
void carve_cave(Level *level, const LevelParams *p, uint32_t seed);

#endif /* BERNIE_LEVEL_CAVE_H */
