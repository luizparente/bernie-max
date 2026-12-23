/*
 * fx_icicles.[ch] - The burst of a shattered icicle cluster (see fx_icicles.h).
 */
#include "presentation/fx_icicles.h"

#include <math.h>

#include "core/rng.h"
#include "presentation/fx_emit.h"

#define FAN_LOW  0.17f      /* the fan of splinters leaves the floor between these angles (as a share of pi) above the horizon... */
#define FAN_HIGH 0.83f      /* ...never down into it */
#define PI_F     3.14159265f
#define LAND_SHARE 0.9f     /* a splinter is gone just before it would drop back to the floor it left: it never sinks into it */

static void burst(Fx *fx, const Icicle *icicle)
{
    static const Tint ice[3] = { TINT_ICE, TINT_SNOW, TINT_ICE };
    static const Tint snow[3] = { TINT_SNOW, TINT_ICE, TINT_SNOW };
    const Vec2 at = fx_vec2(icicle->x, icicle->top + icicle->fell + ICICLE_LENGTH_PX - 2.0f);       /* where its tip struck */
    for (int i = 0; i < FX_ICICLE_SHARDS; i++) {
        const float angle = -PI_F * rng_float(&fx->rng, FAN_LOW, FAN_HIGH);
        const float speed = rng_float(&fx->rng, 0.5f, 1.0f) * FX_ICICLE_SHARD_SPEED;
        const float up = -sinf(angle) * speed;                                                   /* px/s upward */
        fx_emit(fx, PARTICLE_SHARD, ice[i % 3], fx_vec2(at.x + rng_float(&fx->rng, -4.0f, 4.0f), at.y),
                fx_vec2(cosf(angle) * speed, -up), LAND_SHARE * 2.0f * up / FX_SHARD_GRAVITY);
    }
    fx_emit_burst(fx, PARTICLE_PUFF, snow, 3, at, 4, 60.0f, 0.7f);                              /* the snow thrown up where it landed */
    fx_emit_burst(fx, PARTICLE_FLECK, snow, 3, at, 8, 110.0f, 0.6f);
    fx_emit_burst(fx, PARTICLE_SPARKLE, ice, 3, fx_vec2(at.x, at.y - 5.0f), 5, 60.0f, 0.5f);
}

static void field(Fx *fx, const IcicleField *icicles)
{
    for (int i = 0; i < MAX_ICICLES; i++) {
        if (icicles->items[i].events & ICICLE_EVENT_SHATTER) {
            burst(fx, &icicles->items[i]);
        }
    }
}

void fx_observe_icicles(Fx *fx, const Game *game)
{
    field(fx, &game->pass.icicles);
    field(fx, &game->wreck.icicles);
    field(fx, &game->fort.icicles);
    field(fx, &game->falls.icicles);
    field(fx, &game->hotsprings.drips);
}
