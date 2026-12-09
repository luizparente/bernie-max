/*
 * fx_bats.[ch] - The bats: the flash of eyes igniting, a shower of dust off the roof as one lets go, sparks when one is hit.
 */
#include "presentation/fx_bats.h"

#include "presentation/fx_emit.h"

void fx_observe_bats(Fx *fx, const Game *game)
{
    static const Tint plum[3] = { TINT_PLUM, TINT_SNOW, TINT_PLUM };
    static const Tint dust[2] = { TINT_DIRT, TINT_DIRT };
    for (int i = 0; i < MAX_BATS; i++) {
        const Bat *bat = &game->bats.items[i];
        if (bat->events & BAT_EVENT_WAKE) {
            /* Dust and grit shaken off the roof where it hung, and a spark where its eyes caught. */
            fx_emit_burst(fx, PARTICLE_FLECK, dust, 2, fx_vec2(bat->perch.x, bat->perch.y + 2.0f), 8, 40.0f, 0.7f);
            fx_emit_burst(fx, PARTICLE_SPARKLE, plum, 3, bat->pos, 4, 30.0f, 0.3f);
        }
        if (bat->events & BAT_EVENT_STRUCK) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, plum, 3, bat->pos, 10, 110.0f, 0.5f);
            fx_emit_burst(fx, PARTICLE_PUFF, plum, 3, bat->pos, 3, 30.0f, 0.4f);
        }
    }
}
