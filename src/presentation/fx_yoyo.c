/*
 * fx_yoyo.[ch] - The Clockwork Yo-Yo (see fx_yoyo.h).
 */
#include "presentation/fx_yoyo.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

void fx_observe_yoyo(Fx *fx, const Game *game)
{
    static const Tint brass[3] = { TINT_GOLD, TINT_SNOW, TINT_GOLD };
    const Yoyo *yoyo = &game->yoyo;
    if (yoyo_striking(yoyo) && (int)(game->level_ticks) % 3 == 0) {
        fx_emit_burst(fx, PARTICLE_SPARKLE, brass, 3, yoyo->pos, 1, 12.0f, 0.3f);
    }
    if (yoyo->events & YOYO_EVENT_HIT) {
        fx_emit_burst(fx, PARTICLE_SPARKLE, brass, 3, yoyo->pos, 6, 70.0f, 0.4f);
    }
}
