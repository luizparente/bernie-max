/*
 * sfx_sledge_off.[ch] - The wreck's sledge ride heard (see the header).
 */
#include "sound/sfx_sledge_off.h"

#include "sound/sfx_emit.h"
#include "world/game_sledge_off.h"

void sfx_observe_sledge_off(Sfx *sfx, const Game *game)
{
    const float x = game_sledge_off_pos(game).x;
    if (game_sledge_off_just_landed(game)) {
        sfx_emit(sfx, game, SOUND_SLIDE_HOP, x, 0.0f);
    }
    if (game_sledge_off_just_shoved(game)) {
        sfx_emit(sfx, game, SOUND_SLIDE_LAUNCH, x, 0.0f);
    }
}
