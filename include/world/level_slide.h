/*
 * level_slide.[ch] - What makes a level Glacier Slide: the mountain.
 *
 * There is no ground to lay, no hazard and no tile: the map is a stub (SLIDE_MAP_COLS wide) and the level carries the whole course
 * (slide_course.h), built from the seed and the stage's density. Spawn is where the sledge starts.
 */
#ifndef BERNIE_LEVEL_SLIDE_H
#define BERNIE_LEVEL_SLIDE_H

#include <stdbool.h>

#include "world/levelgen.h"

/* Builds the mountain of `seed` into the (stub) `level`. False when memory runs out (the level then owns nothing of it). */
bool carve_slide(Level *level, const LevelParams *p, uint32_t seed);

#endif /* BERNIE_LEVEL_SLIDE_H */
