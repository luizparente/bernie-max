/*
 * sfx_constructs.[ch] - The village's springs and spikes (see sfx_constructs.h).
 */
#include "sound/sfx_constructs.h"

#include "core/config.h"
#include "sound/sfx_emit.h"

void sfx_observe_constructs(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_SPRINGS; i++) {
        const Spring *spring = &game->springs.items[i];
        if (spring->active && (spring->events & SPRING_EVENT_BOUNCE)) {
            sfx_emit(sfx, game, SOUND_SPRING_BOING, spring->feet.x, spring->tall ? -0.12f : 0.1f);     /* the red one a little lower */
        }
    }
    for (int i = 0; i < MAX_SPIKES; i++) {
        const Spike *spike = &game->spikes.items[i];
        if (spike->active && (spike->events & SPIKE_EVENT_HIT)) {
            sfx_emit(sfx, game, game->mine.present ? SOUND_SPIKE_RUST : SOUND_SPIKE_CLINK, spike->feet.x + (float)(spike->tiles * TILE_SIZE) / 2.0f, 0.08f);
        }
    }
}
