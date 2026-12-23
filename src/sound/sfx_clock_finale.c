/*
 * sfx_clock_finale.[ch] - Midnight: the jammed gear snapping free, and the great bell's strokes.
 */
#include "sound/sfx_clock_finale.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.08f
void sfx_observe_clock_finale(Sfx *sfx, const Game *game)
{
    if (!game->clocktower.present) {
        return;
    }
    const Clocktower *tower = &game->clocktower;
    const float x = sfx_player_x(game);
    if (tower->events & CLOCK_EVENT_SNAP) {
        sfx_emit(sfx, game, SOUND_GEAR_FREE, x, 0.0f);
    }
    if (tower->events & CLOCK_EVENT_TOLL) {
        sfx_emit(sfx, game, SOUND_MIDNIGHT_TOLL, x, 0.0f);
    }
}
