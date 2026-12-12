/*
 * fx_presses.[ch] - The workshop's stamping presses (see fx_presses.h).
 */
#include "presentation/fx_presses.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

void fx_observe_presses(Fx *fx, const Game *game)
{
    static const Tint sparks[3] = { TINT_GOLD, TINT_EMBER, TINT_SNOW };
    static const Tint dust[3] = { TINT_SNOW, TINT_COCOA, TINT_SNOW };
    for (int i = 0; i < MAX_PRESSES; i++) {
        const Press *press = &game->workshop.presses.items[i];
        if (press->events & PRESS_EVENT_SLAM) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, sparks, 3, fx_vec2(press->base.x, press->base.y - 4.0f), 8, 90.0f, 0.5f);
            fx_emit_dust(fx, fx_vec2(press->base.x, press->base.y), 6, 50.0f, 12.0f);
        }
        if (press->events & PRESS_EVENT_WARN) {
            fx_emit_burst(fx, PARTICLE_FLECK, dust, 3, fx_vec2(press->base.x, press->base.y - (float)(PRESS_RAISED_ROWS * TILE_SIZE)), 3, 20.0f, 0.5f);
        }
    }
}
