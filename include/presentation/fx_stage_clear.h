/*
 * fx_stage_clear.[ch] - Fireworks when a stage is won.
 */
#ifndef BERNIE_FX_STAGE_CLEAR_H
#define BERNIE_FX_STAGE_CLEAR_H

#include "presentation/fx.h"

/*
 * From the tick the goal pole is touched (game->clear_ticks is 1) bursts of
 * coloured sparkles go off above Bernie, a few a second, until the stage ends.
 */
void fx_observe_stage_clear(Fx *fx, const Game *game);

#endif /* BERNIE_FX_STAGE_CLEAR_H */
