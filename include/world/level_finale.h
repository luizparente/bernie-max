/*
 * level_finale.[ch] - What the two last stages share once the floor is laid: the flat ground of the fight at the end, its walls and floor line, the Witch waiting to be called, and finding where
 * the ground is in a column.
 */
#ifndef BERNIE_LEVEL_FINALE_H
#define BERNIE_LEVEL_FINALE_H

#include <stdint.h>

#include "world/levelgen.h"

/* The first row of ground going down column `col` (not a brick or a present over it), or -1 over a pit. */
int level_finale_ground_row(const TileMap *map, int col);

/* Is the ground at `col` flat and open for `half` columns either side? Gives its world y. */
bool level_finale_flat(const TileMap *map, int col, int half, float *floor_y);

/* Readies `level->finale` for a stage of `kind` whose fight is over the last FINALE_CHAMBER_COLS columns, for `rounds` rounds. */
void level_finale_begin(Level *level, FinaleKind kind, uint32_t seed, int rounds, bool can_summon);

#endif /* BERNIE_LEVEL_FINALE_H */
