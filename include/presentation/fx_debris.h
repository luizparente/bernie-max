/*
 * fx_debris.[ch] - Sparkles of a present or cane breaking, and how a piece of
 *   debris looks.
 */
#ifndef BERNIE_FX_DEBRIS_H
#define BERNIE_FX_DEBRIS_H

#include "presentation/fx.h"

/*
 * Every shattered block makes exactly one piece at grid cell (0, 0), so those
 * pieces, caught in the tick they appear, say where and what just broke.
 */
void fx_observe_debris(Fx *fx, const Game *game);

#endif /* BERNIE_FX_DEBRIS_H */
