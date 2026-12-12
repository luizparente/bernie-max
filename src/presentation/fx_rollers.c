/*
 * fx_rollers.[ch] - The workshop's rolling toys (see fx_rollers.h).
 */
#include "presentation/fx_rollers.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

void fx_observe_rollers(Fx *fx, const Game *game)
{
    static const Tint plastic[3] = { TINT_RED, TINT_GOLD, TINT_ICE };
    const RollerField *rollers = &game->workshop.rollers;
    for (int i = 0; i < MAX_CHUTES; i++) {
        if (rollers->chutes[i].events & CHUTE_EVENT_DROP) {
            fx_emit_burst(fx, PARTICLE_PUFF, plastic, 3, rollers->chutes[i].mouth, 3, 24.0f, 0.4f);
        }
    }
    for (int i = 0; i < MAX_ROLLERS; i++) {
        const Roller *roller = &rollers->items[i];
        if (roller->events & ROLLER_EVENT_POP) {
            fx_emit_burst(fx, PARTICLE_FLECK, plastic, 3, fx_vec2(roller->body.pos.x + roller->body.size.x / 2.0f, roller->body.pos.y + roller->body.size.y / 2.0f), 8, 70.0f, 0.5f);
        }
    }
}
