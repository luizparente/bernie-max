/*
 * fx_piranhas.[ch] - The Icefang Piranhas' water: the splash where one leaps out and where it falls back in.
 */
#include "presentation/fx_piranhas.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

void fx_observe_piranhas(Fx *fx, const Game *game)
{
    if (!game->falls.present) {
        return;
    }
    static const Tint water[3] = { TINT_ICE, TINT_SNOW, TINT_ICE };
    for (int i = 0; i < MAX_PIRANHAS; i++) {
        const Piranha *piranha = &game->falls.piranhas.items[i];
        if (piranha->events & (PIRANHA_EVENT_LEAP | PIRANHA_EVENT_SPLASH)) {
            fx_emit_burst(fx, PARTICLE_FLECK, water, 3, fx_vec2(piranha->home_x, piranha->water_y), 14, 90.0f, 0.6f);
            fx_emit_burst(fx, PARTICLE_PUFF, water, 2, fx_vec2(piranha->home_x, piranha->water_y - 2.0f), 3, 30.0f, 0.5f);
        }
    }
}
