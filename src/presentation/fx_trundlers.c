/*
 * fx_trundlers.[ch] - The Tin Soldier Trundlers (see fx_trundlers.h).
 */
#include "presentation/fx_trundlers.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

void fx_observe_trundlers(Fx *fx, const Game *game)
{
    static const Tint tin[TRUNDLER_COATS][3] = {                                   /* the flecks of each coat: red, blue, green, gold, violet, orange */
        { TINT_RED, TINT_GOLD, TINT_SNOW }, { TINT_ICE, TINT_GOLD, TINT_SNOW }, { TINT_GREEN, TINT_GOLD, TINT_SNOW },
        { TINT_GOLD, TINT_SNOW, TINT_GOLD }, { TINT_MAGIC_VIOLET, TINT_GOLD, TINT_SNOW }, { TINT_FLAME, TINT_GOLD, TINT_SNOW } };
    static const Tint ice[3] = { TINT_ICE, TINT_SNOW, TINT_ICE };
    for (int i = 0; i < MAX_TRUNDLERS; i++) {
        const Trundler *trundler = &game->workshop.trundlers.items[i];
        if (trundler->events == 0) {
            continue;
        }
        const Vec2 at = fx_vec2(trundler->body.pos.x + trundler->body.size.x / 2.0f, trundler->body.pos.y + trundler->body.size.y / 2.0f);
        const Tint *coat = tin[trundler->coat];
        if (trundler->events & TRUNDLER_EVENT_STOMPED) {
            fx_emit_burst(fx, PARTICLE_FLECK, coat, 3, at, 10, 80.0f, 0.6f);
            fx_emit_burst(fx, PARTICLE_PUFF, coat, 3, at, 3, 30.0f, 0.4f);
        }
        if (trundler->events & TRUNDLER_EVENT_STRUCK) {
            fx_emit_burst(fx, PARTICLE_FLECK, coat, 3, at, 12, 100.0f, 0.7f);
            fx_emit_burst(fx, PARTICLE_SPARKLE, coat, 3, at, 4, 40.0f, 0.4f);
        }
        if (trundler->events & TRUNDLER_EVENT_FROZEN) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, ice, 3, at, 10, 90.0f, 0.5f);
        }
        if (trundler->events & TRUNDLER_EVENT_THAWED) {
            fx_emit_burst(fx, PARTICLE_FLECK, ice, 3, at, 10, 60.0f, 0.5f);
        }
    }
}
