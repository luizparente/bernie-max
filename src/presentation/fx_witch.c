/*
 * fx_witch.[ch] - The witch's magic (see fx_witch.h).
 */
#include "presentation/fx_witch.h"

#include "core/config.h"

#include "presentation/fx_emit.h"

#define BRISTLES_DX (-42.0f)     /* where the straw ends, in her own picture (witch_point) */
#define BRISTLES_DY 5.5f
#define HEAD_DX      7.0f
#define HEAD_DY    (-17.5f)

/* The screen point `at` (pixels of the screen) as a world point of the particles. */
static Vec2 in_world(const Game *game, Vec2 at)
{
    return (Vec2){ game->camera.x + at.x, at.y };
}

void fx_observe_witch(Fx *fx, const Game *game)
{
    const Witch *witch = &game->witch;
    if (!witch_flying(witch)) {
        return;
    }
    static const Tint magic[3] = { TINT_MAGIC_GREEN, TINT_MAGIC_PINK, TINT_MAGIC_VIOLET };
    static const Tint embers[2] = { TINT_FLAME, TINT_GOLD };
    const Vec2 tail = in_world(game, witch_point(witch, BRISTLES_DX, BRISTLES_DY));
    const long tick = (long)(witch->time / TICK_DT + 0.5f);
    fx_emit(fx, PARTICLE_SPARKLE, magic[tick % 3], tail,
            fx_vec2(rng_float(&fx->rng, -14.0f, 14.0f), rng_float(&fx->rng, -14.0f, 10.0f)), rng_float(&fx->rng, 0.6f, 1.1f));
    if (tick % 2 == 0) {
        fx_emit(fx, PARTICLE_EMBER, embers[(tick / 2) % 2], tail,
                fx_vec2(rng_float(&fx->rng, -26.0f, -4.0f), rng_float(&fx->rng, -12.0f, 8.0f)), rng_float(&fx->rng, 0.5f, 0.9f));
    }
    const Vec2 head = in_world(game, witch_point(witch, HEAD_DX, HEAD_DY));
    if (witch->events & WITCH_EVENT_HA) {
        fx_emit_burst(fx, PARTICLE_SPARKLE, magic, 3, head, 9, 70.0f * witch->scale, 0.55f);
    }
    if (witch->events & WITCH_EVENT_PASS) {
        fx_emit_burst(fx, PARTICLE_SPARKLE, magic, 3, in_world(game, witch->pos), 26, 130.0f * witch->scale, 0.9f);
    }
}
