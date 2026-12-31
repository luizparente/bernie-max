/*
 * fx_barney.[ch] - Barney's dust (see fx_barney.h).
 */
#include "presentation/fx_barney.h"

#include "presentation/fx_emit.h"

void fx_observe_barney(Fx *fx, const Game *game)
{
    static const Tint snow[3] = { TINT_SNOW, TINT_ICE, TINT_SNOW };
    static const Tint dust[3] = { TINT_COCOA, TINT_DIRT, TINT_COCOA };
    static const Tint puff[3] = { TINT_SNOW, TINT_GOLD, TINT_SNOW };
    const Barney *barney = &game->barney;
    if (!barney->present) {
        return;
    }
    const Vec2 paws = fx_vec2(barney->feet.x, barney->feet.y - 1.0f);
    if (barney->events & (BARNEY_EVENT_LEAP | BARNEY_EVENT_LAND)) {
        fx_emit_burst(fx, PARTICLE_FLECK, game->player.snowless ? dust : snow, 3, paws, 4, 34.0f, 0.3f);
    }
    if (barney->events & BARNEY_EVENT_REJOIN) {
        const Vec2 here = fx_vec2(barney->feet.x, barney->feet.y - BARNEY_HEIGHT / 2.0f);
        fx_emit_burst(fx, PARTICLE_PUFF, puff, 3, barney->from, 6, 40.0f, 0.5f);
        fx_emit_burst(fx, PARTICLE_PUFF, puff, 3, here, 6, 40.0f, 0.5f);
    }
}
