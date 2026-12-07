/*
 * fx_shooting_star.[ch] - The shooting star that crosses the sky now and then.
 */
#include "presentation/fx_shooting_star.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

#define SHOOTING_STAR_LIFE_S    0.75f

void update_shooting_star(Fx *fx)
{
    ShootingStar *s = &fx->shooting_star;

    if (s->active) {
        s->age += TICK_DT;
        s->pos.x += s->vel.x * TICK_DT;
        s->pos.y += s->vel.y * TICK_DT;
        s->active = s->age < SHOOTING_STAR_LIFE_S;
    } else if (fx->time >= fx->next_star_time) {
        s->active = true;
        s->age = 0.0f;
        s->pos = fx_vec2(rng_float(&fx->rng, 0.35f, 0.95f) * (float)fx->view_w,
                      rng_float(&fx->rng, 6.0f, 50.0f));
        s->vel = fx_vec2(-rng_float(&fx->rng, 150.0f, 210.0f),
                      rng_float(&fx->rng, 35.0f, 70.0f));
        fx->next_star_time = fx->time + rng_float(&fx->rng, 9.0f, 24.0f);
    }
}
