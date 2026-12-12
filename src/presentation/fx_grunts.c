/*
 * fx_grunts.[ch] - The Gumdrop Grunts (see fx_grunts.h).
 */
#include "presentation/fx_grunts.h"

#include "presentation/fx_emit.h"

void fx_observe_grunts(Fx *fx, const Game *game)
{
    static const Tint jelly[3] = { TINT_CANDY, TINT_CREAM, TINT_MINT };
    static const Tint ice[3] = { TINT_ICE, TINT_SNOW, TINT_ICE };
    for (int i = 0; i < MAX_GRUNTS; i++) {
        const Grunt *grunt = &game->grunts.items[i];
        if (grunt->events == 0) {
            continue;
        }
        const Vec2 at = { grunt->body.pos.x + grunt->body.size.x / 2.0f, grunt->body.pos.y + grunt->body.size.y / 2.0f };
        if (grunt->events & GRUNT_EVENT_STOMPED) {
            fx_emit_burst(fx, PARTICLE_PUFF, jelly, 3, at, 4, 40.0f, 0.4f);
            fx_emit_burst(fx, PARTICLE_FLECK, jelly, 3, at, 10, 80.0f, 0.6f);
        }
        if (grunt->events & GRUNT_EVENT_STRUCK) {
            fx_emit_burst(fx, PARTICLE_FLECK, jelly, 3, at, 12, 100.0f, 0.7f);
            fx_emit_burst(fx, PARTICLE_SPARKLE, jelly, 3, at, 4, 40.0f, 0.4f);
        }
        if (grunt->events & GRUNT_EVENT_FROZEN) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, ice, 3, at, 10, 90.0f, 0.5f);
        }
        if (grunt->events & GRUNT_EVENT_THAWED) {
            fx_emit_burst(fx, PARTICLE_FLECK, ice, 3, at, 10, 60.0f, 0.5f);
        }
    }
}
