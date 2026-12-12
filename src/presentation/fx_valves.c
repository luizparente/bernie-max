/*
 * fx_valves.[ch] - The workshop's valves (see fx_valves.h).
 */
#include "presentation/fx_valves.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

void fx_observe_valves(Fx *fx, const Game *game)
{
    static const Tint steam[3] = { TINT_SNOW, TINT_GOLD, TINT_SNOW };
    for (int i = 0; i < MAX_VALVES; i++) {
        const Valve *valve = &game->workshop.valves.items[i];
        if (valve->events & VALVE_EVENT_TURN) {
            fx_emit_burst(fx, PARTICLE_PUFF, steam, 3, valve->pos, 4, 30.0f, 0.6f);
            fx_emit_burst(fx, PARTICLE_SPARKLE, steam, 3, valve->pos, 4, 40.0f, 0.4f);
        }
    }
}
