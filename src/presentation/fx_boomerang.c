/*
 * fx_boomerang.[ch] - The golden boomerang's glittering trail.
 */
#include "presentation/fx_boomerang.h"

#include <math.h>

#include "presentation/fx_emit.h"

bool fx_boomerang_trail(const Fx *fx, int age, Vec2 *at)
{
    if (age < 0 || age >= fx->boom_trail_len) {
        return false;
    }
    *at = fx->boom_trail[age];
    return true;
}

void fx_observe_boomerang(Fx *fx, const Game *game)
{
    static const Tint gold[3] = { TINT_GOLD, TINT_SNOW, TINT_GOLD };
    const Player *player = &game->player;
    const Boomerang *boom = &player->boomerang;

    const BoomerangPickup *item = &game->boomerang_item;
    if (fx->boom_item_standing && !item->active) {
        fx_emit_burst(fx, PARTICLE_SPARKLE, gold, 3,
                   fx_vec2(item->base.x, item->base.y - BOOMERANG_HEIGHT / 2.0f),
                   12, 70.0f, 0.65f);
    }
    fx->boom_item_standing = item->active;

    /* Winding up: sparks drawn in toward the fist. */
    const Vec2 hand = player_boomerang_hand(player);
    const bool throwing = player->boom_active &&
                          player->boom_time < PLAYER_BOOM_RELEASE;
    if (throwing) {
        const float charge = player->boom_time / PLAYER_BOOM_RELEASE;
        const Vec2 fist = fx_vec2(
            player->body.pos.x + player->body.size.x / 2.0f -
                (float)player->facing * 9.0f,
            player->body.pos.y + player->body.size.y - 17.0f);
        if (player->boom_time >= PLAYER_BOOM_COIL_END &&
            rng_float(&fx->rng, 0.0f, 1.0f) < 0.35f + 0.5f * charge) {
            const float angle = rng_float(&fx->rng, 0.0f, 6.2831853f);
            const float reach = rng_float(&fx->rng, 8.0f, 14.0f);
            fx_emit(fx, PARTICLE_SPARKLE, TINT_GOLD,
                 fx_vec2(fist.x + cosf(angle) * reach, fist.y + sinf(angle) * reach),
                 fx_vec2(-cosf(angle) * reach * 3.0f, -sinf(angle) * reach * 3.0f),
                 0.2f);
        }
        if (!fx->boom_was_throwing && player->on_ground) {
            /* Bracing: the snow kicks up under his feet (not in the air). */
            fx_emit_dust(fx, fx_player_feet(player), 2, 22.0f, 10.0f);
        }
    }
    fx->boom_was_throwing = throwing;

    if (boom->events & BOOMERANG_EVENT_LAUNCHED) {
        const float dir = (float)boom->dir;
        for (int i = 0; i < 10; i++) {
            const float spread = rng_float(&fx->rng, -0.9f, 0.9f);
            const float speed = rng_float(&fx->rng, 60.0f, 170.0f);
            fx_emit(fx, PARTICLE_SPARKLE, i % 3 == 1 ? TINT_SNOW : TINT_GOLD,
                 fx_vec2(boom->origin.x, boom->origin.y),
                 fx_vec2(dir * cosf(spread) * speed,
                      sinf(spread) * speed - 18.0f),
                 rng_float(&fx->rng, 0.25f, 0.5f));
        }
        /* The lunge kicks up a fan of snow, thrown backwards (not in the air). */
        if (player->on_ground) {
            fx_emit_dust(fx, fx_player_feet(player), 4, 38.0f, 14.0f);
        }
        fx->boom_ticks = 0;
        fx->boom_trail_len = 0;
    }

    if (boom->flying) {
        fx->boom_ticks++;
        for (int i = FX_BOOM_TRAIL - 1; i > 0; i--) {
            fx->boom_trail[i] = fx->boom_trail[i - 1];
        }
        fx->boom_trail[0] = boom->pos;
        if (fx->boom_trail_len < FX_BOOM_TRAIL) {
            fx->boom_trail_len++;
        }
        if (fx->boom_ticks % 2 == 0) {
            fx_emit(fx, PARTICLE_SPARKLE, fx->boom_ticks % 6 == 0 ? TINT_SNOW : TINT_GOLD,
                 fx_vec2(boom->pos.x + rng_float(&fx->rng, -5.0f, 5.0f),
                      boom->pos.y + rng_float(&fx->rng, -5.0f, 5.0f)),
                 fx_vec2(rng_float(&fx->rng, -14.0f, 14.0f),
                      rng_float(&fx->rng, -14.0f, 10.0f)),
                 rng_float(&fx->rng, 0.25f, 0.42f));
        }
        if (boom->events & (BOOMERANG_EVENT_TURNED | BOOMERANG_EVENT_CLINK)) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, gold, 3, boom->pos,
                       (boom->events & BOOMERANG_EVENT_CLINK) ? 9 : 7, 70.0f, 0.45f);
        }
        if (boom->events & BOOMERANG_EVENT_HIT) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, gold, 3, boom->pos, 8, 90.0f, 0.4f);
        }
    } else {
        fx->boom_trail_len = 0;
    }

    if (boom->events & BOOMERANG_EVENT_CAUGHT) {
        fx_emit_burst(fx, PARTICLE_SPARKLE, gold, 3, hand, 10, 80.0f, 0.5f);
    }
}
