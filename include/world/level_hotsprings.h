/*
 * level_hotsprings.[ch] - Lays the Hot Springs (the brief's Level Flow, in order): the Snowy Trail downhill, the Bathhouse Terraces with the Crane Fan at their far end, the Geyser Field, the Hidden
 * Cave Spring behind its steam curtain (the optional route: over the rock or through it), the Misty Cliffs Run and the lookout with its pole. The whole level is a walk of its own, a pure function of
 * (seed, params) with its own random streams; the other stages' generator is not touched by it.
 */
#ifndef BERNIE_LEVEL_HOTSPRINGS_H
#define BERNIE_LEVEL_HOTSPRINGS_H

#include <stdint.h>

#include "world/levelgen.h"

/* `level->map` is allocated and empty. */
void level_build_hotsprings(Level *level, const LevelParams *params, uint32_t seed);

#endif /* BERNIE_LEVEL_HOTSPRINGS_H */
