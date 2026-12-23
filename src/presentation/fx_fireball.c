/*
 * fx_fireball.[ch] - The Fire Lantern's effects.
 */
#include "presentation/fx_fireball.h"

#include "items/sunbeam.h"
#include "presentation/fx_emit.h"

bool fx_fireball_trail(const Fx *fx, int age, Vec2 *at)
{
    if (age < 0 || age >= fx->fire_trail_len) {
        return false;
    }
    *at = fx->fire_trail[age];
    return true;
}

void fx_observe_fireball(Fx *fx, const Game *game)
{
    static const Tint flame[3] = { TINT_FLAME, TINT_GOLD, TINT_EMBER };
    static const Tint sugar[3] = { TINT_MINT, TINT_CREAM, TINT_CANDY };      /* the Pop Cannon's disc and swirl */
    const Fireball *ball = &game->fireball;
    static const Tint ghost[3] = { TINT_MAGIC_GREEN, TINT_MINT, TINT_CREAM };        /* the Ghost Bow's arrow */
    static const Tint gold[3] = { TINT_GOLD, TINT_CREAM, TINT_SYRUP };                 /* the Golden Reins' lasso */
    const Tint *fire = ball->kind == FIREBALL_FLAME ? flame : (ball->kind == FIREBALL_ARROW ? ghost : (ball->kind == FIREBALL_LASSO ? gold : sugar));
    static const Tint light[3] = { TINT_CREAM, TINT_GOLD, TINT_ICE };                  /* the Sunlight Hand Mirror's beam */
    if (sunbeam_is(ball->kind)) {
        fire = light;
    }
    const Rect box = fireball_rect(ball);
    const bool rope = ball->kind == FIREBALL_LASSO && fireball_present(ball);
    if (fx->lasso_out && !rope) {                       /* the rope is all out, or has done its work: its end goes in a glint, it does not just blink off */
        fx_emit_burst(fx, PARTICLE_SPARKLE, gold, 3, fx->lasso_tip, 8, 50.0f, 0.4f);
        fx_emit_burst(fx, PARTICLE_EMBER, gold, 3, fx->lasso_tip, 5, 40.0f, 0.4f);
    }
    fx->lasso_out = rope;
    if (rope) {
        fx->lasso_tip = fx_vec2(box.x + box.w / 2.0f, box.y + box.h / 2.0f);
    }
    const Vec2 middle = sunbeam_is(ball->kind) ? fx_vec2(ball->pos.x + FIREBALL_SIZE / 2.0f, ball->pos.y + FIREBALL_SIZE / 2.0f) : fx_vec2(box.x + box.w / 2.0f, box.y + box.h / 2.0f);

    if (ball->events & FIREBALL_EVENT_LAUNCHED) {
        fx_emit_burst(fx, PARTICLE_EMBER, fire, 3, middle, 9, 70.0f, 0.5f);
        fx->fire_trail_len = 0;
        fx->fire_ticks = 0;
    }

    if (fireball_flying(ball) && !ball->fresh) {
        fx->fire_ticks++;
        for (int i = FX_FIRE_TRAIL - 1; i > 0; i--) {
            fx->fire_trail[i] = fx->fire_trail[i - 1];
        }
        fx->fire_trail[0] = middle;
        if (fx->fire_trail_len < FX_FIRE_TRAIL) {
            fx->fire_trail_len++;
        }
        if (ball->kind == FIREBALL_ARROW && fx->fire_ticks % 3 == 0) {          /* a present's own smoke: a wisp left hanging in the air where the arrow has been */
            fx_emit(fx, PARTICLE_SMOKE, TINT_MAGIC_GREEN, fx_vec2(middle.x - (float)ball->dir * 6.0f, middle.y), fx_vec2(rng_float(&fx->rng, -3.0f, 3.0f), -10.0f * rng_float(&fx->rng, 0.8f, 1.2f)),
                    rng_float(&fx->rng, 1.0f, 1.6f));
        }
        /* It sheds embers behind it: they hang in the air where it has been, drifting up as they cool. */
        for (int i = 0; i < 2; i++) {
            fx_emit(fx, PARTICLE_EMBER, fire[(fx->fire_ticks + i) % 3],
                    fx_vec2(middle.x - (float)ball->dir * rng_float(&fx->rng, 2.0f, 8.0f),
                            middle.y + rng_float(&fx->rng, -3.0f, 3.0f)),
                    fx_vec2(-(float)ball->dir * rng_float(&fx->rng, 4.0f, 26.0f), rng_float(&fx->rng, -22.0f, 6.0f)),
                    rng_float(&fx->rng, 0.3f, 0.6f));
        }
    } else {
        fx->fire_trail_len = 0;
    }

    if (ball->events & FIREBALL_EVENT_BOUNCED) {
        fx_emit_burst(fx, PARTICLE_SPARKLE, fire, 3, middle, 8, 90.0f, 0.4f);
    }
    if (ball->events & FIREBALL_EVENT_BURNED) {
        fx_emit_burst(fx, PARTICLE_EMBER, fire, 3, middle, 8, 80.0f, 0.5f);
    }
    if (ball->events & (FIREBALL_EVENT_FLARED | FIREBALL_EVENT_STRUCK)) {
        fx_emit_burst(fx, PARTICLE_EMBER, fire, 3, middle, 14, 110.0f, 0.6f);
        fx_emit_burst(fx, PARTICLE_SPARKLE, fire, 3, middle, 6, 90.0f, 0.4f);
    }
}
