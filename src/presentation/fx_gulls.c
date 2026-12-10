/*
 * fx_gulls.[ch] - The gulls (see fx_gulls.h).
 */
#include "presentation/fx_gulls.h"

#include "presentation/fx_emit.h"

void fx_observe_gulls(Fx *fx, const Game *game)
{
    static const Tint feathers[3] = { TINT_FEATHER, TINT_SNOW, TINT_FEATHER };
    static const Tint ice[3] = { TINT_ICE, TINT_SNOW, TINT_ICE };
    for (int i = 0; i < MAX_GULLS; i++) {
        const Gull *gull = &game->gulls.items[i];
        if (!gull->active || gull->events == 0) {
            continue;
        }
        if (gull->events & GULL_EVENT_NOTICE) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, feathers, 3, gull->pos, 3, 30.0f, 0.3f);
        }
        if (gull->events & GULL_EVENT_STRUCK) {
            fx_emit_burst(fx, PARTICLE_FLECK, feathers, 3, gull->pos, 14, 90.0f, 0.8f);
            fx_emit_burst(fx, PARTICLE_PUFF, feathers, 3, gull->pos, 3, 30.0f, 0.5f);
        }
        if (gull->events & GULL_EVENT_FROZEN) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, ice, 3, gull->pos, 10, 90.0f, 0.5f);
        }
        if (gull->events & GULL_EVENT_THAWED) {
            fx_emit_burst(fx, PARTICLE_FLECK, ice, 3, gull->pos, 10, 60.0f, 0.5f);
        }
    }
}
