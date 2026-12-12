/*
 * fx_chuggers.[ch] - The Choo-Choo Chuggers (see fx_chuggers.h).
 */
#include "presentation/fx_chuggers.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

void fx_observe_chuggers(Fx *fx, const Game *game)
{
    static const Tint smoke[3] = { TINT_SNOW, TINT_SOOT, TINT_SNOW };
    static const Tint sparks[3] = { TINT_GOLD, TINT_EMBER, TINT_GOLD };
    static const Tint tin[3] = { TINT_GOLD, TINT_RED, TINT_SNOW };
    static const Tint ice[3] = { TINT_ICE, TINT_SNOW, TINT_ICE };
    for (int i = 0; i < MAX_CHUGGERS; i++) {
        const Chugger *chugger = &game->workshop.chuggers.items[i];
        if (!chugger->active) {
            continue;
        }
        const Vec2 at = fx_vec2(chugger->body.pos.x + chugger->body.size.x / 2.0f, chugger->body.pos.y + chugger->body.size.y / 2.0f);
        const Vec2 stack = fx_vec2(chugger->body.pos.x + chugger->body.size.x / 2.0f + (float)chugger->facing * 6.0f, chugger->body.pos.y - 2.0f);
        if (chugger->state == CHUGGER_WHISTLING && (int)(chugger->timer / TICK_DT) % 4 == 0) {
            fx_emit_burst(fx, PARTICLE_PUFF, smoke, 3, stack, 1, 24.0f, 0.7f);
        }
        if (chugger->state == CHUGGER_CHARGING && (int)(chugger->travelled / 5.0f) % 3 == 0 && (chugger->events & CHUGGER_EVENT_SPARK) == 0) {
            fx_emit_burst(fx, PARTICLE_PUFF, smoke, 3, stack, 1, 18.0f, 0.5f);
        }
        if (chugger->events & CHUGGER_EVENT_SPARK) {
            fx_emit_burst(fx, PARTICLE_EMBER, sparks, 3, fx_vec2(chugger->body.pos.x + chugger->body.size.x / 2.0f - (float)chugger->facing * 10.0f, chugger->body.pos.y + chugger->body.size.y), 3, 55.0f, 0.5f);
        }
        if (chugger->events & CHUGGER_EVENT_HIT) {
            fx_emit_burst(fx, PARTICLE_FLECK, tin, 3, at, 14, 110.0f, 0.7f);
            fx_emit_burst(fx, PARTICLE_PUFF, smoke, 3, stack, 4, 40.0f, 0.6f);
        }
        if (chugger->events & CHUGGER_EVENT_CLANK) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, sparks, 3, at, 3, 50.0f, 0.3f);
        }
        if (chugger->events & CHUGGER_EVENT_FROZEN) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, ice, 3, at, 10, 90.0f, 0.5f);
        }
        if (chugger->events & CHUGGER_EVENT_THAWED) {
            fx_emit_burst(fx, PARTICLE_FLECK, ice, 3, at, 10, 60.0f, 0.5f);
        }
    }
}
