/*
 * fx_tinsel.[ch] - The workshop's tangled tinsel: a shower of glitter when he brushes it. (see fx_tinsel.h)
 */
#include "presentation/fx_tinsel.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

void fx_observe_tinsel(Fx *fx, const Game *game)
{
    static const Tint glitter[3] = { TINT_SNOW, TINT_GOLD, TINT_SNOW };
    for (int i = 0; i < MAX_TINSELS; i++) {
        const Tinsel *tinsel = &game->workshop.tinsels.items[i];
        if (tinsel->events & TINSEL_EVENT_TANGLE) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, glitter, 3, (Vec2){ game->player.body.pos.x + game->player.body.size.x / 2.0f, game->player.body.pos.y }, 8, 36.0f, 0.7f);
        }
    }
}
