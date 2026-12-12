/*
 * fx_syrup.[ch] - The village's syrup (see fx_syrup.h).
 */
#include "presentation/fx_syrup.h"

#include "core/config.h"
#include "presentation/fx_emit.h"
#include "world/game_syrup.h"

void fx_observe_syrup(Fx *fx, const Game *game)
{
    static const Tint splash[3] = { TINT_SYRUP, TINT_GOLD, TINT_SYRUP };
    if (game->syrup_falls > fx->last_syrup_falls) {
        /* He has gone in: a fat crown of syrup, a few sticky drops and a glint of sugar where he went under. */
        const Vec2 at = fx_vec2(game->syrup_x, SYRUP_SURFACE_Y);
        fx_emit_burst(fx, PARTICLE_FLECK, splash, 3, at, 24, 110.0f, 1.0f);
        fx_emit_burst(fx, PARTICLE_PUFF, splash, 3, at, 3, 30.0f, 0.7f);
        fx_emit_burst(fx, PARTICLE_SPARKLE, splash, 3, at, 5, 70.0f, 0.5f);
    }
    fx->last_syrup_falls = game->syrup_falls;
    if (game->params.theme != LEVEL_THEME_VILLAGE || !rng_percent(&fx->rng, SYRUP_BUBBLE_PERCENT_PER_TICK)) {
        return;
    }
    /* A bubble rises from a pit that is on screen. */
    const int first = (int)(game->camera.x / (float)TILE_SIZE);
    const int last = (int)((game->camera.x + (float)game->view_w) / (float)TILE_SIZE);
    const int start = rng_range(&fx->rng, first, last);
    for (int i = 0; i <= last - first; i++) {
        const int col = first + (start - first + i) % (last - first + 1);
        if (syrup_in_column(&game->map, col)) {
            fx_emit(fx, PARTICLE_SPARKLE, TINT_SYRUP,
                    fx_vec2(((float)col + rng_float(&fx->rng, 0.0f, 1.0f)) * (float)TILE_SIZE, SYRUP_SURFACE_Y + 4.0f),
                    fx_vec2(rng_float(&fx->rng, -3.0f, 3.0f), rng_float(&fx->rng, -20.0f, -8.0f)), rng_float(&fx->rng, 0.4f, 0.8f));
            return;
        }
    }
}
