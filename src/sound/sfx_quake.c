/*
 * sfx_quake.c - What is heard when the mine shakes (see sfx_quake.h).
 */
#include "sound/sfx_quake.h"

#include "sound/sfx_emit.h"

void sfx_observe_quake(Sfx *sfx, const Game *game)
{
    const float x = sfx_player_x(game);
    if (game->quake.events & QUAKE_EVENT_RUMBLE) {
        sfx_emit(sfx, game, SOUND_QUAKE_RUMBLE, x, 0.0f);
    }
    if (game->quake.events & QUAKE_EVENT_HEAVE) {
        sfx_emit(sfx, game, SOUND_QUAKE_HEAVE, x, 0.06f);
    }
}
