/*
 * fx_water.[ch] - The lake's water (see fx_water.h).
 */
#include "presentation/fx_water.h"

#include "core/config.h"
#include "presentation/fx_emit.h"
#include "world/game_water.h"

void fx_observe_water(Fx *fx, const Game *game)
{
    static const Tint spray[3] = { TINT_WATER, TINT_SNOW, TINT_WATER };
    if (game->water_falls > fx->last_water_falls) {
        /* He has gone in: a crown of spray, droplets and a ring of foam where he went under. */
        const Vec2 at = fx_vec2(game->water_x, WATER_SURFACE_Y);
        fx_emit_burst(fx, PARTICLE_FLECK, spray, 3, at, 26, 140.0f, 0.9f);
        fx_emit_burst(fx, PARTICLE_PUFF, spray, 3, at, 4, 40.0f, 0.6f);
        fx_emit_burst(fx, PARTICLE_SPARKLE, spray, 3, at, 6, 80.0f, 0.5f);
    }
    fx->last_water_falls = game->water_falls;
    if ((game->params.theme != LEVEL_THEME_LAKE && !game->wreck.present && !game->fort.present) || !rng_percent(&fx->rng, WATER_BUBBLE_PERCENT_PER_TICK)) {
        return;
    }
    /* A bubble rises from a hole that is on screen. */
    const int first = (int)(game->camera.x / (float)TILE_SIZE);
    const int last = (int)((game->camera.x + (float)game->view_w) / (float)TILE_SIZE);
    const int start = rng_range(&fx->rng, first, last);
    for (int i = 0; i <= last - first; i++) {
        const int col = first + (start - first + i) % (last - first + 1);
        if (water_in_column(&game->map, col)) {
            fx_emit(fx, PARTICLE_SPARKLE, TINT_WATER,
                    fx_vec2(((float)col + rng_float(&fx->rng, 0.0f, 1.0f)) * (float)TILE_SIZE, WATER_SURFACE_Y + 4.0f),
                    fx_vec2(rng_float(&fx->rng, -4.0f, 4.0f), rng_float(&fx->rng, -26.0f, -12.0f)), rng_float(&fx->rng, 0.3f, 0.6f));
            return;
        }
    }
}
