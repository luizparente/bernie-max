/*
 * fx_canes.[ch] - Glints of a cane taken or planted.
 */
#include "presentation/fx_canes.h"

#include "presentation/fx_emit.h"

void fx_observe_canes(Fx *fx, const Game *game)
{
    static const Tint candy[2] = { TINT_RED, TINT_SNOW };
    for (int i = 0; i < MAX_CANES; i++) {
        const Cane *cane = &game->canes.items[i];
        if (fx->cane_standing[i] && !cane->active) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, candy, 2,
                       fx_vec2(cane->base.x, cane->base.y - CANE_HEIGHT / 2.0f),
                       6, 55.0f, 0.5f);
        }
        fx->cane_standing[i] = cane->active;
    }
}
