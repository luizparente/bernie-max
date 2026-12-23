/*
 * fx_bow.[ch] - The Ghost Bow's smoke (see fx_bow.h).
 */
#include "presentation/fx_bow.h"

#include <math.h>

#include "core/config.h"
#include "player/player_lantern.h"
#include "presentation/fx_emit.h"
#include "presentation/fx_presents.h"
#include "world/game_lanterns.h"

/* One wisp, if the clock has just crossed a beat (`phase` keeps two of them off the same beat): a present's own numbers. */
static void wisp(Fx *fx, Vec2 at, float phase)
{
    const float then = (fx->time - TICK_DT) / FX_PRESENT_SMOKE_PERIOD_S + phase;
    const float now = fx->time / FX_PRESENT_SMOKE_PERIOD_S + phase;
    if ((int)floorf(then) == (int)floorf(now)) {
        return;
    }
    fx_emit(fx, PARTICLE_SMOKE, TINT_MAGIC_GREEN, fx_vec2(at.x + rng_float(&fx->rng, -3.0f, 3.0f), at.y),
            fx_vec2(rng_float(&fx->rng, -2.0f, 2.0f), -FX_PRESENT_SMOKE_RISE_PX_S * rng_float(&fx->rng, 0.8f, 1.2f)), rng_float(&fx->rng, 1.6f, 2.2f));
}

void fx_observe_bow(Fx *fx, const Game *game)
{
    for (int i = 0; i < GAME_LANTERNS; i++) {
        const FireLanternPickup *item = game_lantern_place(game, i);
        if (item->active && item->bow) {
            wisp(fx, fx_vec2(item->base.x, item->base.y - 26.0f), 0.0f);          /* off the top of the bow */
            wisp(fx, fx_vec2(item->base.x, item->base.y - 14.0f), 0.5f);          /* and off its belly */
        }
    }
    const Player *player = &game->player;
    if (player->has_lantern && player->lantern_is_bow) {
        const Vec2 hand = player_lantern_hand(player);
        wisp(fx, fx_vec2(hand.x, hand.y - 9.0f), 0.25f);
    }
}
