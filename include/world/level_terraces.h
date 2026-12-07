/*
 * level_terraces.[ch] - Terraces: stone-brick ledges above the path, a ladder
 *   beside each and a snowman on every platform.
 */
#ifndef BERNIE_LEVEL_TERRACES_H
#define BERNIE_LEVEL_TERRACES_H

#include "world/levelgen.h"

/*
 * Walks the finished layout for flat, clear stretches (the same ground level,
 * with open air up to the top of the first ledge) and, by chance, gives each
 * one a terrace. A stretch must leave TERRACE_MARGIN_COLS clear at both ends,
 * so nothing hangs over a hazard; a terrace never overlaps floating bricks.
 * Random from a stream of its own, so the layout below is the same with or
 * without it.
 */
void carve_terraces(Level *level, const LevelParams *p, uint32_t seed);

/*
 * The boomerang is found beside a snowman, between BOOMERANG_FIRST_SHARE and
 * BOOMERANG_LAST_SHARE of the way through the level, and every level has it. When
 * chance (the terraces) left no snowman in that stretch with room beside it, a
 * terrace is built there: on one of the flat, clear stretches in it, picked at
 * random, from streams of their own so what chance did make is left alone. (Not
 * when terraces are switched off: then it is stuck in the snow instead.)
 * Returns false when no stretch in the range can take a terrace.
 */
bool force_terrace(Level *level, const LevelParams *p, uint32_t seed,
                   int first_col, int last_col);

#endif /* BERNIE_LEVEL_TERRACES_H */
