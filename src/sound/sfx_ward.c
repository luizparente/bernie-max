/*
 * sfx_ward.[ch] - See sfx_ward.h.
 */
#include "sound/sfx_ward.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.12f

void sfx_observe_ward(Sfx *sfx, const Game *game)
{
    if (game->ward.count > 0) {
        sfx_emit(sfx, game, SOUND_BELL_DEFLECT, game->ward.at[0].x, SPREAD);
    }
}
