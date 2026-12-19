/*
 * fx_coins.[ch] - Coins: the glitter of a new one, the flight to the counter,
 *   the counter's swell.
 */
#include "presentation/fx_coins.h"

#include <math.h>

#include "core/config.h"
#include "presentation/fx_emit.h"
#include "ui/hud.h"

/*
 * ---- Gold coins ---------------------------------------------------------------
 * A coin leaves the present in a flash of gold glitter, trails sparkles while it
 * is in the air, kicks up a glint and a puff at each bounce, and goes with a
 * little pop of sparkles when its time is up. One Bernie takes bursts into
 * sparkles and then flies, spinning, up to the money counter in the corner
 * (with the glints trailing it), where it lands with a flash: only then does the
 * counter count it (money_shown), swelling a little as it does.
 */
#define COIN_FLY_SECONDS       0.62f

#define COIN_FLY_STAGGER       0.07f    /* between coins taken in the same tick */

#define MONEY_POP_FADE         3.6f     /* per second: the counter swells for ~0.28 s */

#define COIN_TRAIL_SPEED       70.0f

/* Where the flight of a coin has got to, and which way it is going. */
bool fx_flyer_position(const Fx *fx, const MoneyFlyer *flyer, Vec2 *out)
{
    if (!flyer->active || flyer->age < 0.0f) {
        return false;
    }
    const float t = fminf(flyer->age / flyer->life, 1.0f);
    const HudMoney hud = hud_money_layout(fx->view_w, fx->money_shown, HUD_SCALE);
    const Vec2 to = fx_vec2((float)hud.dollar_cx, (float)hud.dollar_cy);
    /* It hangs a moment, then whips in: slow out of the gate, quick at the end. */
    const float e = powf(t, 2.3f);
    /* The path swings out to one side and arches up, closing on the counter. */
    const float arch = sinf(3.14159265f * t) * (1.0f - t * 0.4f);
    out->x = flyer->from.x + (to.x - flyer->from.x) * e +
             flyer->bend * arch * 26.0f;
    out->y = flyer->from.y + (to.y - flyer->from.y) * e - arch * 34.0f;
    return true;
}

bool fx_launch_flyer(Fx *fx, Vec2 from, int stagger)
{
    for (int k = 0; k < FX_MAX_FLYERS; k++) {
        if (!fx->flyers[k].active) {
            fx->flyers[k] = (MoneyFlyer){
                true,
                from,
                COIN_FLY_STAGGER * (float)stagger,
                0.0f,
                COIN_FLY_SECONDS * rng_float(&fx->rng, 0.9f, 1.1f),
                rng_float(&fx->rng, 0.0f, 1.0f) < 0.5f ? -1.0f : 1.0f };
            fx->flyers[k].age = -fx->flyers[k].delay;
            return true;
        }
    }
    return false;
}

void fx_observe_coins(Fx *fx, const Game *game)
{
    static const Tint gold[3] = { TINT_GOLD, TINT_SNOW, TINT_GOLD };
    int taken_now = 0;

    for (int i = 0; i < MAX_COINS; i++) {
        const Coin *coin = &game->coins.items[i];
        if (!coin->active) {
            /* Gone without being taken: its time was up. */
            if (fx->coin_was_active[i] && !fx->coin_was_taken[i]) {
                fx_emit_burst(fx, PARTICLE_SPARKLE, gold, 3, fx->coin_last[i], 5, 55.0f,
                           0.5f);
            }
            fx->coin_was_active[i] = false;
            fx->coin_was_taken[i] = false;
            continue;
        }
        const Vec2 mid = fx_vec2(coin->body.pos.x + coin->body.size.x / 2.0f,
                              coin->body.pos.y + coin->body.size.y / 2.0f);
        const Vec2 feet = fx_vec2(mid.x, coin->body.pos.y + coin->body.size.y);

        if (coin->age <= 1.5f * TICK_DT) {          /* out of the present just now */
            fx->coin_bounces[i] = 0;
            fx->coin_trail[i] = 0;
            fx->coin_was_taken[i] = false;
            fx_emit_burst(fx, PARTICLE_SPARKLE, gold, 3, mid, 5, 120.0f, 0.55f);
            fx_emit_burst(fx, PARTICLE_FLECK, gold, 3, mid, 3, 90.0f, 0.5f);
        }
        if (coin->taken && !fx->coin_was_taken[i]) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, gold, 3, mid, 8, 130.0f, 0.5f);
            if (fx_launch_flyer(fx, fx_vec2(mid.x - game->camera.x, mid.y), taken_now)) {
                taken_now++;
            }
            /* (Every flyer busy: fx_update_money lets the counter catch up.) */
        }
        if (coin->bounces > fx->coin_bounces[i] && !coin->taken) {
            const float strength = fx->coin_bounces[i] == 0 ? 1.0f : 0.6f;
            fx->coin_bounces[i] = (uint8_t)coin->bounces;
            fx_emit_burst(fx, PARTICLE_SPARKLE, gold, 3, feet, 2 + (int)(2.0f * strength),
                       70.0f * strength, 0.38f);
            fx_emit_dust(fx, feet, strength > 0.9f ? 2 : 1, 22.0f * strength,
                      10.0f * strength);
        }
        /* In the air a coin leaves a twinkling trail. */
        const float speed = sqrtf(coin->body.vel.x * coin->body.vel.x +
                                  coin->body.vel.y * coin->body.vel.y);
        if (!coin->resting && !coin->taken && speed > COIN_TRAIL_SPEED &&
            fx->coin_trail[i]++ % 2 == 0) {
            fx_emit(fx, PARTICLE_SPARKLE, TINT_GOLD,
                 fx_vec2(mid.x + rng_float(&fx->rng, -2.0f, 2.0f),
                      mid.y + rng_float(&fx->rng, -2.0f, 2.0f)),
                 fx_vec2(rng_float(&fx->rng, -10.0f, 10.0f),
                      rng_float(&fx->rng, -12.0f, 4.0f)),
                 rng_float(&fx->rng, 0.2f, 0.32f));
        }
        fx->coin_was_active[i] = true;
        fx->coin_was_taken[i] = coin->taken;
        fx->coin_last[i] = mid;
    }
}

void fx_update_money(Fx *fx, const Game *game)
{
    bool any = false;
    for (int i = 0; i < FX_MAX_FLYERS; i++) {
        MoneyFlyer *flyer = &fx->flyers[i];
        if (!flyer->active) {
            continue;
        }
        any = true;
        flyer->age += TICK_DT;
        if (flyer->age >= flyer->life) {
            flyer->active = false;
            if (fx->money_shown < game->money) {
                fx->money_shown += COIN_VALUE;
            }
            fx->money_pop = 1.0f;
        }
    }
    fx->money_pop = fmaxf(fx->money_pop - MONEY_POP_FADE * TICK_DT, 0.0f);
    /* Nothing in the air: the counter must read the truth (a new game, a flyer
     * lost to a full table), and it never reads more than he has. */
    if ((!any && fx->money_shown != game->money) || fx->money_shown > game->money) {
        if (fx->money_shown < game->money) {
            fx->money_pop = 1.0f;
        }
        fx->money_shown = game->money;
    }
}
