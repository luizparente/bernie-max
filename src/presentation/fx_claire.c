/*
 * fx_claire.[ch] - Claire's puffs (see fx_claire.h).
 */
#include "presentation/fx_claire.h"

#include "presentation/fx_emit.h"

void fx_observe_claire(Fx *fx, const Game *game)
{
    static const Tint puff[3] = { TINT_MAGIC_PINK, TINT_SNOW, TINT_MAGIC_PINK };
    static const Tint glint[3] = { TINT_SNOW, TINT_GOLD, TINT_MAGIC_PINK };
    const Claire *claire = &game->claire;
    if (!claire->present || !(claire->events & CLAIRE_EVENT_REJOIN)) {
        return;
    }
    const Vec2 here = fx_vec2(claire_center_x(claire), claire_feet_y(claire) - claire->player.body.size.y / 2.0f);
    fx_emit_burst(fx, PARTICLE_PUFF, puff, 3, claire->from, 7, 40.0f, 0.5f);       /* where she was... */
    fx_emit_burst(fx, PARTICLE_PUFF, puff, 3, here, 7, 40.0f, 0.5f);             /* ...and where she is */
    fx_emit_burst(fx, PARTICLE_SPARKLE, glint, 3, here, 6, 70.0f, 0.4f);
}
