/*
 * fx_emit.[ch] - Spawning particles: one, a dust puff, a burst. Shared by
 *   every observer.
 */
#include "presentation/fx_emit.h"

#include <math.h>

void fx_emit(Fx *fx, ParticleKind kind, Tint tint, Vec2 pos, Vec2 vel,
             float life)
{
    Particle *p = &fx->particles[fx->next_particle];
    fx->next_particle = (fx->next_particle + 1) % FX_MAX_PARTICLES;
    *p = (Particle){ true, kind, tint, pos, vel, 0.0f, life };
}

Vec2 fx_vec2(float x, float y)
{
    return (Vec2){ x, y };
}

void fx_emit_dust(Fx *fx, Vec2 feet, int count, float spread, float lift)
{
    for (int i = 0; i < count; i++) {
        const float side = (i % 2 == 0) ? -1.0f : 1.0f;
        fx_emit(fx, PARTICLE_PUFF, TINT_SNOW,
             fx_vec2(feet.x + side * rng_float(&fx->rng, 0.0f, 4.0f),
                  feet.y - rng_float(&fx->rng, 0.5f, 2.0f)),
             fx_vec2(side * rng_float(&fx->rng, 0.4f, 1.0f) * spread,
                  -rng_float(&fx->rng, 0.3f, 1.0f) * lift),
             rng_float(&fx->rng, 0.28f, 0.42f));
    }
}

void fx_emit_burst(Fx *fx, ParticleKind kind, const Tint *tints,
                   int tint_count, Vec2 at, int count, float speed,
                   float life)
{
    for (int i = 0; i < count; i++) {
        const float angle = rng_float(&fx->rng, 0.0f, 6.2831853f);
        const float v = rng_float(&fx->rng, 0.45f, 1.0f) * speed;
        fx_emit(fx, kind, tints[i % tint_count],
             fx_vec2(at.x + rng_float(&fx->rng, -3.0f, 3.0f),
                  at.y + rng_float(&fx->rng, -3.0f, 3.0f)),
             fx_vec2(cosf(angle) * v, sinf(angle) * v - speed * 0.35f),
             life * rng_float(&fx->rng, 0.7f, 1.0f));
    }
}

Vec2 fx_player_feet(const Player *player)
{
    return fx_vec2(player->body.pos.x + player->body.size.x / 2.0f,
                player->body.pos.y + player->body.size.y);
}
