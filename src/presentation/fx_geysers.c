/*
 * fx_geysers.[ch] - The freezing geysers' water: bubbles' mist while one boils, and spray and ice dust off the top of its column.
 */
#include "presentation/fx_geysers.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

void fx_observe_geysers(Fx *fx, const Game *game)
{
    if (!game->falls.present) {
        return;
    }
    static const Tint spray[3] = { TINT_SNOW, TINT_ICE, TINT_SNOW };
    for (int i = 0; i < MAX_GEYSERS; i++) {
        const Geyser *geyser = &game->falls.geysers.items[i];
        const Vec2 mouth = fx_vec2(geyser->x, geyser->floor_y - 3.0f);
        if (geyser->state == GEYSER_BUBBLING && ((int)(geyser->timer * TICKS_PER_SECOND) % 6) == 0) {
            fx_emit(fx, PARTICLE_BREATH, TINT_SNOW, fx_vec2(mouth.x + rng_float(&fx->rng, -3.0f, 3.0f), mouth.y), fx_vec2(rng_float(&fx->rng, -6.0f, 6.0f), -22.0f), 0.7f);
        }
        if (geyser->events & GEYSER_EVENT_ERUPT) {
            fx_emit_burst(fx, PARTICLE_PUFF, spray, 3, mouth, 6, 40.0f, 0.6f);
        }
        if (geyser->state == GEYSER_ERUPTING && ((int)(geyser->timer * TICKS_PER_SECOND) % 3) == 0) {
            fx_emit(fx, PARTICLE_FLECK, spray[(int)(geyser->timer * TICKS_PER_SECOND) % 3], fx_vec2(geyser->x + rng_float(&fx->rng, -5.0f, 5.0f), mouth.y - (float)(GEYSER_HEIGHT_ROWS * TILE_SIZE)),
                    fx_vec2(rng_float(&fx->rng, -40.0f, 40.0f), rng_float(&fx->rng, -30.0f, 10.0f)), 0.5f);
        }
    }
}
