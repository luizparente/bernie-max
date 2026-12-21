/*
 * fx_walruses.[ch] - The Walrus Bruisers' slam: snow and ice thrown up along the floor where it comes down.
 */
#include "presentation/fx_walruses.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

void fx_observe_walruses(Fx *fx, const Game *game)
{
    if (!game->falls.present) {
        return;
    }
    static const Tint chips[3] = { TINT_SNOW, TINT_ICE, TINT_SNOW };
    for (int i = 0; i < MAX_WALRUSES; i++) {
        const Walrus *walrus = &game->falls.walruses.items[i];
        if (walrus->events & WALRUS_EVENT_SLAM) {
            const Vec2 feet = fx_vec2(walrus->body.pos.x + walrus->body.size.x / 2.0f, walrus->body.pos.y + walrus->body.size.y);
            fx_emit_dust(fx, feet, 14, 120.0f, 40.0f);
            fx_emit_burst(fx, PARTICLE_FLECK, chips, 3, fx_vec2(feet.x, feet.y - 2.0f), 16, 130.0f, 0.7f);
        }
    }
}
