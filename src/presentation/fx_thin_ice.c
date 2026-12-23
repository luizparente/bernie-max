/*
 * fx_thin_ice.[ch] - The lake's thin ice (see fx_thin_ice.h).
 */
#include "presentation/fx_thin_ice.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

/* The top of the ice floor: the surface the patches lie in. */
static float ice_top(const Game *game)
{
    return (float)((game->map.rows - 2) * TILE_SIZE);
}

void fx_observe_thin_ice(Fx *fx, const Game *game)
{
    static const Tint frozen[3] = { TINT_ICE, TINT_SNOW, TINT_ICE };
    static const Tint bamboo[3] = { TINT_GOLD, TINT_MINT, TINT_DIRT };       /* the springs' crumbling planks throw splinters, not ice */
    const Tint *ice = game->hotsprings.present ? bamboo : frozen;
    static const Tint spray[3] = { TINT_WATER, TINT_SNOW, TINT_WATER };
    for (int i = 0; i < game->thin_ice.count; i++) {
        const ThinPatch *patch = &game->thin_ice.items[i];
        const float left = (float)(patch->col * TILE_SIZE);
        const float width = (float)(patch->cols * TILE_SIZE);
        const float top = ice_top(game);
        if (patch->events & THIN_ICE_EVENT_STEP) {
            fx_emit_burst(fx, PARTICLE_PUFF, ice, 3, fx_vec2(left + width / 2.0f, top), 2, 18.0f, 0.4f);
        }
        if (patch->events & THIN_ICE_EVENT_CRACK) {
            /* Chips jump off along the new crack, and a glint runs down it. */
            for (int k = 0; k < 6; k++) {
                const float x = left + rng_float(&fx->rng, 0.0f, width);
                fx_emit(fx, PARTICLE_FLECK, ice[k % 3], fx_vec2(x, top),
                        fx_vec2(rng_float(&fx->rng, -26.0f, 26.0f), rng_float(&fx->rng, -70.0f, -30.0f)),
                        rng_float(&fx->rng, 0.3f, 0.6f));
            }
            fx_emit_burst(fx, PARTICLE_SPARKLE, ice, 3, fx_vec2(left + rng_float(&fx->rng, 0.0f, width), top), 3, 30.0f, 0.4f);
        }
        if (patch->events & THIN_ICE_EVENT_BREAK) {
            /* It goes: shards into the water and a fountain of spray along the whole hole. */
            for (int k = 0; k < patch->cols * 7; k++) {
                const float x = left + rng_float(&fx->rng, 0.0f, width);
                fx_emit(fx, PARTICLE_FLECK, ice[k % 3], fx_vec2(x, top),
                        fx_vec2(rng_float(&fx->rng, -40.0f, 40.0f), rng_float(&fx->rng, -90.0f, -20.0f)),
                        rng_float(&fx->rng, 0.4f, 0.9f));
                fx_emit(fx, PARTICLE_FLECK, spray[k % 3], fx_vec2(x, WATER_SURFACE_Y),
                        fx_vec2(rng_float(&fx->rng, -30.0f, 30.0f), rng_float(&fx->rng, -150.0f, -60.0f)),
                        rng_float(&fx->rng, 0.5f, 1.0f));
            }
            fx_emit_burst(fx, PARTICLE_PUFF, spray, 3, fx_vec2(left + width / 2.0f, top + 4.0f), 5, 36.0f, 0.6f);
        }
    }
}
