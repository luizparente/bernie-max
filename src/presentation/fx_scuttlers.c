/*
 * fx_scuttlers.[ch] - The buried Scuttlers' effects (see fx_scuttlers.h).
 */
#include "presentation/fx_scuttlers.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

void fx_observe_scuttlers(Fx *fx, const Game *game)
{
    static const Tint chips[3] = { TINT_SNOW, TINT_ICE, TINT_DIRT };         /* snow, ice and the brown of splintered planks */
    if (!game->wreck.present) {
        return;
    }
    for (int i = 0; i < MAX_SCUTTLERS; i++) {
        const Scuttler *scuttler = &game->wreck.scuttlers.items[i];
        const Vec2 at = fx_vec2(scuttler->body.pos.x + scuttler->body.size.x / 2.0f, scuttler->body.pos.y + scuttler->body.size.y - 2.0f);
        if (scuttler->state == SCUTTLER_TREMBLING && ((int)(scuttler->timer * TICKS_PER_SECOND) % 3) == 0) {
            fx_emit(fx, PARTICLE_FLECK, chips[(int)(scuttler->timer * TICKS_PER_SECOND) % 3], fx_vec2(at.x + rng_float(&fx->rng, -8.0f, 8.0f), at.y),
                    fx_vec2(rng_float(&fx->rng, -14.0f, 14.0f), rng_float(&fx->rng, -60.0f, -24.0f)), 0.4f);
        }
        if (scuttler->events & SCUTTLER_EVENT_BURST) {
            fx_emit_burst(fx, PARTICLE_FLECK, chips, 3, at, 18, 110.0f, 0.7f);
            fx_emit_burst(fx, PARTICLE_PUFF, chips, 2, at, 4, 24.0f, 0.5f);
        }
    }
}
