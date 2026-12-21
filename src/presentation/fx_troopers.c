/*
 * fx_troopers.[ch] - The Frost Penguin Troopers' snow: a trail kicked up behind one that slides, and a puff at the end of its slide.
 */
#include "presentation/fx_troopers.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

void fx_observe_troopers(Fx *fx, const Game *game)
{
    if (!game->falls.present) {
        return;
    }
    static const Tint snow[2] = { TINT_SNOW, TINT_ICE };
    for (int i = 0; i < MAX_TROOPERS; i++) {
        const Trooper *trooper = &game->falls.troopers.items[i];
        const Vec2 at = fx_vec2(trooper->body.pos.x + trooper->body.size.x / 2.0f - (float)trooper->facing * 8.0f, trooper->body.pos.y + trooper->body.size.y - 2.0f);
        if (trooper->state == TROOPER_SLIDING && ((int)(trooper->timer * TICKS_PER_SECOND) % 2) == 0) {
            fx_emit(fx, PARTICLE_FLECK, snow[(int)(trooper->timer * TICKS_PER_SECOND) % 2], fx_vec2(at.x, at.y - rng_float(&fx->rng, 0.0f, 3.0f)),
                    fx_vec2(-(float)trooper->facing * rng_float(&fx->rng, 20.0f, 60.0f), rng_float(&fx->rng, -50.0f, -20.0f)), 0.45f);
        }
        if (trooper->events & TROOPER_EVENT_DIZZY) {
            fx_emit_burst(fx, PARTICLE_PUFF, snow, 2, at, 5, 40.0f, 0.5f);
        }
    }
}
