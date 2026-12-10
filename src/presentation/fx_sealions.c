/*
 * fx_sealions.[ch] - The sealions (see fx_sealions.h).
 */
#include "presentation/fx_sealions.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

void fx_observe_sealions(Fx *fx, const Game *game)
{
    static const Tint ice[3] = { TINT_ICE, TINT_SNOW, TINT_ICE };
    static const Tint spray[3] = { TINT_WATER, TINT_SNOW, TINT_WATER };
    static const Tint fur[3] = { TINT_FUR, TINT_FUR, TINT_SNOW };
    for (int i = 0; i < MAX_SEALIONS; i++) {
        const Sealion *s = &game->sealions.items[i];
        if (!s->active || s->events == 0) {
            continue;
        }
        const Vec2 feet = fx_vec2(s->body.pos.x + s->body.size.x / 2.0f, s->body.pos.y + s->body.size.y);
        const Vec2 mouth = fx_vec2(s->body.pos.x + s->body.size.x / 2.0f + (float)s->facing * 22.0f, s->body.pos.y + 6.0f);
        if (s->events & SEALION_EVENT_SNORE) {
            fx_emit(fx, PARTICLE_BREATH, TINT_SNOW, mouth, fx_vec2((float)s->facing * 10.0f, -12.0f), 1.1f);
        }
        if (s->events & SEALION_EVENT_ROAR) {
            /* A great blast of steam from the open jaws, and the snow shaken off its back. */
            for (int k = 0; k < 5; k++) {
                fx_emit(fx, PARTICLE_BREATH, TINT_SNOW, mouth,
                        fx_vec2((float)s->facing * rng_float(&fx->rng, 24.0f, 60.0f), rng_float(&fx->rng, -26.0f, 6.0f)), 0.8f);
            }
            fx_emit_dust(fx, feet, 4, 30.0f, 12.0f);
        }
        if (s->events & SEALION_EVENT_STEP) {
            fx_emit_dust(fx, feet, 2, 16.0f, 6.0f);
        }
        if (s->events & SEALION_EVENT_STRUCK) {
            fx_emit_burst(fx, PARTICLE_FLECK, fur, 3, fx_vec2(feet.x, feet.y - 14.0f), 12, 100.0f, 0.5f);
            fx_emit_burst(fx, PARTICLE_SPARKLE, ice, 3, fx_vec2(feet.x, feet.y - 14.0f), 5, 90.0f, 0.35f);
        }
        if (s->events & SEALION_EVENT_WARN) {
            fx_emit_burst(fx, PARTICLE_FLECK, ice, 3, fx_vec2(s->home.x, s->home.y), 8, 40.0f, 0.5f);
        }
        if (s->events & SEALION_EVENT_BURST) {
            /* The breach: a ring of ice thrown out and up, a wall of spray, the snow blown off the ice, and a thump of dust. */
            const Vec2 at = fx_vec2(s->home.x, s->home.y);
            for (int k = 0; k < 36; k++) {
                fx_emit(fx, PARTICLE_FLECK, ice[k % 3], fx_vec2(at.x + rng_float(&fx->rng, -26.0f, 26.0f), at.y),
                        fx_vec2(rng_float(&fx->rng, -130.0f, 130.0f), rng_float(&fx->rng, -230.0f, -70.0f)), rng_float(&fx->rng, 0.5f, 1.2f));
            }
            for (int k = 0; k < 30; k++) {
                fx_emit(fx, PARTICLE_FLECK, spray[k % 3], fx_vec2(at.x + rng_float(&fx->rng, -22.0f, 22.0f), WATER_SURFACE_Y),
                        fx_vec2(rng_float(&fx->rng, -80.0f, 80.0f), rng_float(&fx->rng, -260.0f, -110.0f)), rng_float(&fx->rng, 0.6f, 1.3f));
            }
            fx_emit_burst(fx, PARTICLE_PUFF, spray, 3, at, 7, 70.0f, 0.8f);
            fx_emit_burst(fx, PARTICLE_SPARKLE, ice, 3, at, 12, 160.0f, 0.5f);
        }
        if (s->events & SEALION_EVENT_SPLASH) {
            fx_emit_burst(fx, PARTICLE_FLECK, spray, 3, fx_vec2(feet.x, WATER_SURFACE_Y), 30, 150.0f, 1.0f);
            fx_emit_burst(fx, PARTICLE_PUFF, spray, 3, fx_vec2(feet.x, WATER_SURFACE_Y), 4, 40.0f, 0.7f);
        }
        if (s->events & SEALION_EVENT_LAND) {
            fx_emit_dust(fx, feet, 6, 40.0f, 14.0f);
        }
        if (s->events & SEALION_EVENT_FROZEN) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, ice, 3, fx_vec2(feet.x, feet.y - 16.0f), 12, 110.0f, 0.5f);
        }
        if (s->events & SEALION_EVENT_THAWED) {
            fx_emit_burst(fx, PARTICLE_FLECK, spray, 3, fx_vec2(feet.x, feet.y - 16.0f), 14, 80.0f, 0.6f);
        }
    }
}
