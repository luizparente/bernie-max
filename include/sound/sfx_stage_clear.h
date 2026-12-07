/*
 * sfx_stage_clear.[ch] - The fanfare when Bernie touches the goal pole of a stage.
 */
#ifndef BERNIE_SFX_STAGE_CLEAR_H
#define BERNIE_SFX_STAGE_CLEAR_H

#include "sound/sfx.h"

/* Once, on the tick the stage is won (game->clear_ticks is 1). */
void sfx_observe_stage_clear(Sfx *sfx, const Game *game);

#endif /* BERNIE_SFX_STAGE_CLEAR_H */
