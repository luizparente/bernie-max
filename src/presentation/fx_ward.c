/*
 * fx_ward.[ch] - See fx_ward.h.
 */
#include "presentation/fx_ward.h"

#include "presentation/fx_emit.h"

void fx_observe_ward(Fx *fx, const Game *game)
{
    static const Tint silver[3] = { TINT_ICE, TINT_SNOW, TINT_GOLD };
    for (int i = 0; i < game->ward.count; i++) {
        fx_emit_burst(fx, PARTICLE_FLECK, silver, 3, game->ward.at[i], 10, 80.0f, 0.45f);
        fx_emit_burst(fx, PARTICLE_SPARKLE, silver, 3, game->ward.at[i], 4, 30.0f, 0.5f);
    }
}
