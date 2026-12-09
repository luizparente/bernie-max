/*
 * fx_burrowers.[ch] - The worms in the floor: soil crumbling as they tremble, a spray of dirt as they burst out and go back in.
 */
#include "presentation/fx_burrowers.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

void fx_observe_burrowers(Fx *fx, const Game *game)
{
    static const Tint dirt[2] = { TINT_DIRT, TINT_DIRT };
    for (int i = 0; i < MAX_BURROWERS; i++) {
        const Burrower *burrower = &game->burrowers.items[i];
        const Vec2 at = fx_vec2(burrower->spot.x, burrower->spot.y - 2.0f);
        if (burrower->phase == BURROWER_TREMBLE && ((int)(burrower->time * TICKS_PER_SECOND) % 4) == 0) {
            fx_emit(fx, PARTICLE_FLECK, TINT_DIRT, fx_vec2(at.x + rng_float(&fx->rng, -5.0f, 5.0f), at.y),
                    fx_vec2(rng_float(&fx->rng, -12.0f, 12.0f), rng_float(&fx->rng, -50.0f, -20.0f)), 0.4f);
        }
        if (burrower->events & BURROWER_EVENT_BURST) {
            fx_emit_burst(fx, PARTICLE_FLECK, dirt, 2, at, 14, 90.0f, 0.7f);
            fx_emit_burst(fx, PARTICLE_PUFF, dirt, 2, at, 3, 20.0f, 0.5f);
        }
        if (burrower->events & BURROWER_EVENT_STRUCK) {
            fx_emit_burst(fx, PARTICLE_FLECK, dirt, 2, at, 8, 70.0f, 0.5f);
        }
    }
}
