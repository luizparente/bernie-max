/*
 * fx_lava.[ch] - The cave's lava.
 */
#include "presentation/fx_lava.h"

#include "core/config.h"
#include "presentation/fx_emit.h"
#include "world/game_lava.h"

void fx_observe_lava(Fx *fx, const Game *game)
{
    static const Tint fire[3] = { TINT_FLAME, TINT_EMBER, TINT_GOLD };
    if (game->lava_falls > fx->last_lava_falls) {
        /* He has gone in: a fountain of sparks and embers where he went under. */
        const Vec2 at = fx_vec2(game->lava_x, LAVA_SURFACE_Y);
        fx_emit_burst(fx, PARTICLE_EMBER, fire, 3, at, 22, 120.0f, 0.9f);
        fx_emit_burst(fx, PARTICLE_SPARKLE, fire, 3, at, 10, 100.0f, 0.5f);
    }
    fx->last_lava_falls = game->lava_falls;
    if (game->lava_spits.launches > fx->last_lava_spits) {
        /* A blob leaves the lake: a puff of sparks where it went. */
        fx_emit_burst(fx, PARTICLE_EMBER, fire, 3, fx_vec2(game->lava_spits.last_x, LAVA_SURFACE_Y), 7, 70.0f, 0.5f);
    }
    fx->last_lava_spits = game->lava_spits.launches;
    for (int i = 0; i < MAX_LAVA_SPITS; i++) {
        const LavaSpit *spit = &game->lava_spits.items[i];
        if (spit->active && rng_percent(&fx->rng, LAVA_SPIT_TRAIL_PERCENT)) {      /* it sheds embers as it flies */
            fx_emit(fx, PARTICLE_EMBER, fire[i % 3], fx_vec2(spit->pos.x + LAVA_SPIT_SIZE / 2.0f, spit->pos.y + LAVA_SPIT_SIZE / 2.0f),
                    fx_vec2(rng_float(&fx->rng, -14.0f, 14.0f), rng_float(&fx->rng, -10.0f, 18.0f)),
                    rng_float(&fx->rng, 0.3f, 0.6f));
        }
    }

    if (game->params.theme != LEVEL_THEME_CAVE || !rng_percent(&fx->rng, LAVA_EMBER_PERCENT_PER_TICK)) {
        return;
    }
    /* An ember lifts off a lake that is on screen: the first column of lava in view from a random one. */
    const int first = (int)(game->camera.x / (float)TILE_SIZE);
    const int last = (int)((game->camera.x + (float)game->view_w) / (float)TILE_SIZE);
    const int start = rng_range(&fx->rng, first, last);
    for (int i = 0; i <= last - first; i++) {
        const int col = first + (start - first + i) % (last - first + 1);
        if (lava_in_column(&game->map, col)) {
            fx_emit(fx, PARTICLE_EMBER, fire[i % 3],
                    fx_vec2(((float)col + rng_float(&fx->rng, 0.0f, 1.0f)) * (float)TILE_SIZE, LAVA_SURFACE_Y),
                    fx_vec2(rng_float(&fx->rng, -8.0f, 8.0f), rng_float(&fx->rng, -34.0f, -14.0f)),
                    rng_float(&fx->rng, 0.7f, 1.3f));
            return;
        }
    }
}
