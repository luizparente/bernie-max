/*
 * fx_frozen.[ch] - Penguins, worms, bats and burrowers frozen (see fx_frozen.h).
 */
#include "presentation/fx_frozen.h"

#include "presentation/fx_emit.h"

static void frozen_burst(Fx *fx, Vec2 at, bool frozen)
{
    static const Tint ice[3] = { TINT_ICE, TINT_SNOW, TINT_ICE };
    static const Tint drops[3] = { TINT_WATER, TINT_ICE, TINT_WATER };
    fx_emit_burst(fx, frozen ? PARTICLE_SPARKLE : PARTICLE_FLECK, frozen ? ice : drops, 3, at, frozen ? 10 : 12, 80.0f, 0.5f);
}

void fx_observe_frozen(Fx *fx, const Game *game)
{
    for (int i = 0; i < MAX_PENGUINS; i++) {
        const Penguin *p = &game->penguins.items[i];
        if (p->active && p->events != 0) {
            frozen_burst(fx, fx_vec2(p->body.pos.x + p->body.size.x / 2.0f, p->body.pos.y + p->body.size.y / 2.0f),
                         (p->events & PENGUIN_EVENT_FROZEN) != 0);
        }
    }
    for (int i = 0; i < MAX_BATS; i++) {
        const Bat *bat = &game->bats.items[i];
        if (bat->active && (bat->events & (BAT_EVENT_FROZEN | BAT_EVENT_THAWED))) {
            frozen_burst(fx, bat->pos, (bat->events & BAT_EVENT_FROZEN) != 0);
        }
    }
    for (int i = 0; i < MAX_BURROWERS; i++) {
        const Burrower *b = &game->burrowers.items[i];
        if (b->active && (b->events & (BURROWER_EVENT_FROZEN | BURROWER_EVENT_THAWED))) {
            frozen_burst(fx, fx_vec2(b->spot.x, b->spot.y - 8.0f), (b->events & BURROWER_EVENT_FROZEN) != 0);
        }
    }
}
