/*
 * fx_crushers.[ch] - The Candy Cane Crushers (see fx_crushers.h).
 */
#include "presentation/fx_crushers.h"

#include "presentation/fx_emit.h"

void fx_observe_crushers(Fx *fx, const Game *game)
{
    static const Tint sugar[3] = { TINT_CREAM, TINT_SNOW, TINT_CREAM };
    static const Tint candy[3] = { TINT_CANDY, TINT_SNOW, TINT_CANDY };
    static const Tint ice[3] = { TINT_ICE, TINT_SNOW, TINT_ICE };
    for (int i = 0; i < MAX_CRUSHERS; i++) {
        const Crusher *crusher = &game->crushers.items[i];
        if (crusher->events == 0) {
            continue;
        }
        const Vec2 feet = { crusher->body.pos.x + crusher->body.size.x / 2.0f, crusher->body.pos.y + crusher->body.size.y };
        const Vec2 middle = { feet.x, feet.y - crusher->body.size.y / 2.0f };
        if (crusher->events & CRUSHER_EVENT_LAND) {
            fx_emit_burst(fx, PARTICLE_PUFF, sugar, 3, feet, 5, 50.0f, 0.4f);
            fx_emit_burst(fx, PARTICLE_FLECK, sugar, 3, feet, 8, 70.0f, 0.4f);
        }
        if (crusher->events & CRUSHER_EVENT_HIT) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, candy, 3, middle, 8, 80.0f, 0.4f);
        }
        if (crusher->events & CRUSHER_EVENT_BROKEN) {
            fx_emit_burst(fx, PARTICLE_FLECK, candy, 3, middle, 24, 130.0f, 0.9f);
            fx_emit_burst(fx, PARTICLE_PUFF, sugar, 3, middle, 4, 40.0f, 0.5f);
        }
        if (crusher->events & CRUSHER_EVENT_FROZEN) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, ice, 3, middle, 12, 90.0f, 0.5f);
        }
        if (crusher->events & CRUSHER_EVENT_THAWED) {
            fx_emit_burst(fx, PARTICLE_FLECK, ice, 3, middle, 10, 60.0f, 0.5f);
        }
    }
}
