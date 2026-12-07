/*
 * fx_projectiles.[ch] - Trails and bursts of snowballs and thrown canes.
 */
#include "presentation/fx_projectiles.h"

#include "presentation/fx_emit.h"

#define TRAIL_EVERY_TICKS       3

/* Trails and bursts of the balls in one pool; `slot0` offsets its bookkeeping. */
static void fx_observe_pool(Fx *fx, const ProjectilePool *pool, int slot0)
{
    static const Tint snow_only[1] = { TINT_SNOW };
    static const Tint embers[2] = { TINT_RED, TINT_GOLD };

    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *p = &pool->items[i];
        const int slot = slot0 + i;
        const Vec2 centre = fx_vec2(p->body.pos.x + p->body.size.x / 2.0f,
                                 p->body.pos.y + p->body.size.y / 2.0f);

        if (p->state == PROJECTILE_FLYING && p->kind == PROJECTILE_CANE) {
            /* A thrown cane sheds red and white glints. */
            if (++fx->trail_ticks[slot] % TRAIL_EVERY_TICKS == 0) {
                fx_emit(fx, PARTICLE_SPARKLE,
                     (fx->trail_ticks[slot] / TRAIL_EVERY_TICKS) % 2 ? TINT_RED
                                                                    : TINT_SNOW,
                     centre, fx_vec2(rng_float(&fx->rng, -8.0f, 8.0f),
                                  rng_float(&fx->rng, -8.0f, 4.0f)),
                     rng_float(&fx->rng, 0.2f, 0.3f));
            }
        } else if (p->state == PROJECTILE_FLYING && p->kind == PROJECTILE_FOE_BALL) {
            /* A snowman's ball sheds snow and the odd red ember. */
            const int n = ++fx->trail_ticks[slot];
            if (n % 2 == 0) {
                fx_emit(fx, PARTICLE_FLECK, TINT_SNOW, centre,
                     fx_vec2(rng_float(&fx->rng, -10.0f, 10.0f) - p->body.vel.x * 0.08f,
                          rng_float(&fx->rng, -10.0f, 6.0f)),
                     rng_float(&fx->rng, 0.2f, 0.34f));
            }
            if (n % 5 == 0) {
                fx_emit(fx, PARTICLE_SPARKLE, TINT_RED, centre,
                     fx_vec2(rng_float(&fx->rng, -12.0f, 12.0f),
                          rng_float(&fx->rng, -12.0f, 2.0f)),
                     rng_float(&fx->rng, 0.2f, 0.34f));
            }
        } else if (p->state == PROJECTILE_FLYING) {
            if (++fx->trail_ticks[slot] % TRAIL_EVERY_TICKS == 0) {
                fx_emit(fx, PARTICLE_FLECK, TINT_SNOW, centre,
                     fx_vec2(rng_float(&fx->rng, -6.0f, 6.0f),
                          rng_float(&fx->rng, -8.0f, 4.0f)),
                     rng_float(&fx->rng, 0.2f, 0.32f));
            }
        } else {
            fx->trail_ticks[slot] = 0;
        }

        if (fx->last_projectile[slot] == PROJECTILE_FLYING &&
            p->state == PROJECTILE_BURST) {
            const bool foe = p->kind == PROJECTILE_FOE_BALL;
            fx_emit_burst(fx, PARTICLE_FLECK, snow_only, 1, centre, foe ? 12 : 8,
                       foe ? 105.0f : 85.0f, 0.55f);
            fx_emit_dust(fx, fx_vec2(centre.x, centre.y + 3.0f), foe ? 3 : 2, 24.0f, 12.0f);
            if (foe) {
                fx_emit_burst(fx, PARTICLE_SPARKLE, embers, 2, centre, 4, 60.0f, 0.4f);
            }
        }
        fx->last_projectile[slot] = p->state;
    }
}

void fx_observe_projectiles(Fx *fx, const Game *game)
{
    fx_observe_pool(fx, &game->projectiles, 0);
    fx_observe_pool(fx, &game->foe_balls, MAX_PROJECTILES);
}
