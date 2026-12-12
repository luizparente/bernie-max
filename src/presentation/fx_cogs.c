/*
 * fx_cogs.[ch] - The workshop's wall gears: a few sparks where a tooth strikes the floor's edge. (see fx_cogs.h)
 */
#include "presentation/fx_cogs.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

void fx_observe_cogs(Fx *fx, const Game *game)
{
    static const Tint sparks[3] = { TINT_GOLD, TINT_SNOW, TINT_GOLD };
    for (int i = 0; i < MAX_COGS; i++) {
        const Cog *cog = &game->workshop.cogs.items[i];
        if (cog->events & COG_EVENT_TOOTH) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, sparks, 3, (Vec2){ cog->centre.x - COG_RADIUS_PX, cog->centre.y + COG_RADIUS_PX }, 3, 30.0f, 0.3f);
        }
    }
}
