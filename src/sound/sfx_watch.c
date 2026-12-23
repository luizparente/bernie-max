/*
 * sfx_watch.[ch] - The Chrono Pocket Watch: the 'ting' as it comes wound full, the pulse (and the deeper charged one) and the ticks hurrying back as time runs true. Heard wherever he carries it.
 */
#include "sound/sfx_watch.h"

#include "core/tuning.h"
#include "sound/sfx_emit.h"

void sfx_observe_watch(Sfx *sfx, const Game *game)
{
    const Clocktower *tower = &game->clocktower;
    const float x = sfx_player_x(game);
    if (tower->events & CLOCK_EVENT_PULSE) {
        sfx_emit(sfx, game, SOUND_WATCH_PULSE, x, 0.0f);
    }
    if (tower->events & CLOCK_EVENT_PULSE_WIDE) {
        sfx_emit(sfx, game, SOUND_WATCH_WIDE, x, 0.0f);
    }
    if (tower->events & CLOCK_EVENT_TIME_RUNS) {
        sfx_emit(sfx, game, SOUND_WATCH_END, x, 0.0f);
    }
    const Player *him = &game->player;
    const bool full = him->has_lantern && him->lantern_is_watch && him->cannon_charging && him->cannon_charge >= WATCH_CHARGE_TIME;
    if (full && !sfx->watch_charged) {
        sfx_emit(sfx, game, SOUND_WATCH_CHARGED, x, 0.0f);
    }
    sfx->watch_charged = full;
}
