/*
 * fx_particles.[ch] - Ageing and moving the particle pool.
 */
#include "presentation/fx_particles.h"

#include <math.h>

#include "core/config.h"

float particle_progress(const Particle *particle)
{
    const float t = particle->age / particle->life;
    return t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
}

int fx_particle_count(const Fx *fx)
{
    int count = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        count += fx->particles[i].active ? 1 : 0;
    }
    return count;
}

void update_particles(Fx *fx)
{
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        Particle *p = &fx->particles[i];
        if (!p->active) {
            continue;
        }
        p->age += TICK_DT;
        if (p->age >= p->life) {
            p->active = false;
            continue;
        }
        switch (p->kind) {
        case PARTICLE_PUFF:
            p->vel.x *= 0.93f;
            p->vel.y = p->vel.y * 0.93f - 14.0f * TICK_DT;  /* drifts up */
            break;
        case PARTICLE_BREATH:
            p->vel.x *= 0.985f;
            p->vel.y *= 0.99f;
            break;
        case PARTICLE_SPARKLE:
            p->vel.x *= 0.94f;
            p->vel.y = p->vel.y * 0.94f + 60.0f * TICK_DT;
            break;
        case PARTICLE_FLECK:
            p->vel.x *= 0.98f;
            p->vel.y += 260.0f * TICK_DT;
            break;
        case PARTICLE_SHARD:
            p->vel.x *= 0.985f;
            p->vel.y += FX_SHARD_GRAVITY * TICK_DT;           /* heavier than snow: a piece of ice drops */
            break;
        case PARTICLE_EMBER:
            p->vel.x = p->vel.x * 0.97f + sinf(p->age * 9.0f + p->pos.y) * 14.0f * TICK_DT;
            p->vel.y = p->vel.y * 0.97f - 34.0f * TICK_DT;     /* heat carries it up */
            break;
        case PARTICLE_CONTRAIL:
            p->vel.x *= 0.985f;                              /* the air takes what push it was left with: it hangs in the sky */
            p->vel.y *= 0.985f;
            break;
        case PARTICLE_SMOKE:
            p->vel.x = p->vel.x * 0.99f +
                       sinf(p->age * 3.1f + p->pos.y) * 2.5f * TICK_DT;
            p->vel.y *= 0.995f;
            break;
        }
        p->pos.x += p->vel.x * TICK_DT;
        p->pos.y += p->vel.y * TICK_DT;
    }
}
