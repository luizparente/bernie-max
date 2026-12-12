/*
 * fx_constructs.[ch] - The village's springs and spikes (see fx_constructs.h).
 */
#include "presentation/fx_constructs.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

void fx_observe_constructs(Fx *fx, const Game *game)
{
    static const Tint candy[3] = { TINT_MINT, TINT_SNOW, TINT_CANDY };
    static const Tint shards[3] = { TINT_CANDY, TINT_ICE, TINT_SNOW };
    for (int i = 0; i < MAX_SPRINGS; i++) {
        const Spring *spring = &game->springs.items[i];
        if (spring->active && (spring->events & SPRING_EVENT_BOUNCE)) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, candy, 3, fx_vec2(spring->feet.x, spring->feet.y - SPRING_HEIGHT), spring->tall ? 14 : 8, 80.0f, 0.6f);
        }
    }
    for (int i = 0; i < MAX_SPIKES; i++) {
        const Spike *spike = &game->spikes.items[i];
        if (spike->active && (spike->events & SPIKE_EVENT_HIT)) {
            fx_emit_burst(fx, PARTICLE_FLECK, shards, 3, fx_vec2(spike->feet.x + (float)(spike->tiles * TILE_SIZE) / 2.0f, spike->feet.y - SPIKE_HEIGHT / 2.0f), 8, 90.0f, 0.5f);
        }
    }
}
