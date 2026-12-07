/*
 * sfx_stage_clear.[ch] - The fanfare when Bernie touches the goal pole of a stage.
 */
#include "sound/sfx_stage_clear.h"

#include "sound/sfx_emit.h"

void sfx_observe_stage_clear(Sfx *sfx, const Game *game)
{
    if (game->clear_ticks == 1) {
        sfx_emit(sfx, game, SOUND_STAGE_CLEAR, sfx_player_x(game), 0.0f);
    }
}
