/*
 * fx_harpoon.[ch] - The Narwhal Harpoon's ice: a spray of frost where it bites into a wall, and the shards and sparkle of a cracked wall giving way.
 */
#include "presentation/fx_harpoon.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

/* A step that has let go (its time up, or a newer harpoon took its place) breaks into ice: nothing just goes. */
static void steps(Fx *fx, const Game *game, const Tint *ice)
{
    for (int i = 0; i < HARPOON_MAX_STEPS; i++) {
        const HarpoonStep *step = &game->harpoon_steps.items[i];
        if (fx->step_standing[i] && (!step->active || step->col != fx->step_col[i] || step->row != fx->step_row[i])) {
            const Vec2 at = fx_vec2((float)(fx->step_col[i] * TILE_SIZE) + TILE_SIZE / 2.0f, (float)(fx->step_row[i] * TILE_SIZE) + 4.0f);
            fx_emit_burst(fx, PARTICLE_SHARD, ice, 3, at, 8, 60.0f, 0.7f);
            fx_emit_burst(fx, PARTICLE_SPARKLE, ice, 3, at, 3, 30.0f, 0.4f);
        }
        fx->step_standing[i] = step->active;
        fx->step_col[i] = step->col;
        fx->step_row[i] = step->row;
    }
}

void fx_observe_harpoon(Fx *fx, const Game *game)
{
    static const Tint ice[3] = { TINT_ICE, TINT_SNOW, TINT_ICE };
    steps(fx, game, ice);                               /* (the harpoon is carried on: it bites, breaks and makes steps in any stage) */
    const Fireball *fireball = &game->fireball;
    const Rect box = fireball_rect(fireball);
    const Vec2 tip = fx_vec2(fireball->dir > 0 ? box.x + box.w : box.x, box.y + box.h / 2.0f);
    if (fireball->events & FIREBALL_EVENT_STUCK) {
        fx_emit_burst(fx, PARTICLE_FLECK, ice, 3, tip, 10, 70.0f, 0.5f);
        fx_emit_burst(fx, PARTICLE_SPARKLE, ice, 3, tip, 3, 30.0f, 0.5f);
    }
    if (fireball->events & FIREBALL_EVENT_PIERCED) {
        for (int i = 0; i < 12; i++) {
            fx_emit(fx, PARTICLE_SHARD, ice[i % 3], fx_vec2(tip.x, tip.y + rng_float(&fx->rng, -14.0f, 14.0f)),
                    fx_vec2((float)fireball->dir * rng_float(&fx->rng, 20.0f, 110.0f), rng_float(&fx->rng, -110.0f, 30.0f)), 0.7f);
        }
        fx_emit_burst(fx, PARTICLE_SPARKLE, ice, 3, tip, 8, 80.0f, 0.7f);
    }
}
