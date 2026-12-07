/*
 * fx_penguins.[ch] - A penguin struck: sparkles in the air, a burst on the
 *   finishing blow.
 */
#include "presentation/fx_penguins.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

int8_t fx_penguin_state_of(const Penguin *penguin)
{
    return penguin->active ? (int8_t)penguin->state : (int8_t)-1;
}

void fx_observe_penguins(Fx *fx, const Game *game)
{
    static const Tint hit[3] = { TINT_GOLD, TINT_SNOW, TINT_ICE };
    for (int i = 0; i < MAX_PENGUINS; i++) {
        const Penguin *penguin = &game->penguins.items[i];
        const int8_t now = fx_penguin_state_of(penguin);
        const int8_t before = fx->penguin_state[i];
        const Vec2 middle = fx_vec2(penguin->body.pos.x + penguin->body.size.x / 2.0f,
                                 penguin->body.pos.y + penguin->body.size.y / 2.0f);
        const Vec2 feet = fx_vec2(middle.x, penguin->body.pos.y + penguin->body.size.y);

        if (now == PENGUIN_FLYING && before != PENGUIN_FLYING && before >= 0) {
            /* A finishing blow (it was dazed) is a bigger burst. */
            const int pieces = before == PENGUIN_DAZED ? 16 : 9;
            fx_emit_burst(fx, PARTICLE_SPARKLE, hit, 3, middle, pieces, 120.0f, 0.55f);
            fx_emit_burst(fx, PARTICLE_FLECK, hit + 1, 1, middle, 5, 70.0f, 0.6f);
        } else if (now == PENGUIN_FLYING) {
            if (((int)(penguin->timer / TICK_DT) & 1) == 0) {
                fx_emit(fx, PARTICLE_FLECK, TINT_SNOW,
                     fx_vec2(middle.x - (float)penguin->thrown_dir * 4.0f,
                          middle.y + rng_float(&fx->rng, -4.0f, 4.0f)),
                     fx_vec2(-(float)penguin->thrown_dir * rng_float(&fx->rng, 10.0f, 40.0f),
                          rng_float(&fx->rng, -10.0f, 20.0f)),
                     rng_float(&fx->rng, 0.25f, 0.45f));
            }
            if (((int)(penguin->timer / TICK_DT) % 6) == 0) {
                fx_emit(fx, PARTICLE_SPARKLE, TINT_ICE, middle, fx_vec2(0.0f, -6.0f), 0.35f);
            }
        } else if (before == PENGUIN_FLYING && now == PENGUIN_DAZED) {
            fx_emit_dust(fx, feet, 6, 55.0f, 45.0f);
        }
        fx->penguin_state[i] = now;
    }
}
