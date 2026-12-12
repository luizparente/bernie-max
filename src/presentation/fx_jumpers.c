/*
 * fx_jumpers.[ch] - The Jack-in-the-Box Jumpers (see fx_jumpers.h).
 */
#include "presentation/fx_jumpers.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

void fx_observe_jumpers(Fx *fx, const Game *game)
{
    static const Tint confetti[3] = { TINT_RED, TINT_GOLD, TINT_MINT };
    static const Tint ice[3] = { TINT_ICE, TINT_SNOW, TINT_ICE };
    for (int i = 0; i < MAX_JUMPERS; i++) {
        const Jumper *jumper = &game->workshop.jumpers.items[i];
        if (jumper->events == 0) {
            continue;
        }
        const Vec2 top = fx_vec2(jumper->feet.x, jumper->feet.y - JUMPER_BOX_HEIGHT);
        if (jumper->events & JUMPER_EVENT_BURST) {
            fx_emit_burst(fx, PARTICLE_FLECK, confetti, 3, top, 10, 90.0f, 0.7f);
        }
        if (jumper->events & JUMPER_EVENT_STRUCK) {
            fx_emit_burst(fx, PARTICLE_FLECK, confetti, 3, fx_vec2(jumper->feet.x, top.y - JUMPER_REACH_PX), 14, 100.0f, 0.8f);
            fx_emit_burst(fx, PARTICLE_SPARKLE, confetti, 3, fx_vec2(jumper->feet.x, top.y - JUMPER_REACH_PX), 5, 50.0f, 0.5f);
        }
        if (jumper->events & JUMPER_EVENT_FROZEN) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, ice, 3, top, 10, 90.0f, 0.5f);
        }
        if (jumper->events & JUMPER_EVENT_THAWED) {
            fx_emit_burst(fx, PARTICLE_FLECK, ice, 3, top, 10, 60.0f, 0.5f);
        }
    }
}
