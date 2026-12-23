/*
 * fx_debris.[ch] - Sparkles of a present or cane breaking, and how a piece of
 *   debris looks.
 */
#include "presentation/fx_debris.h"

#include <math.h>

#include "core/config.h"
#include "presentation/fx_emit.h"

#define NEW_DEBRIS_AGE          (1.5f * TICK_DT)

int fx_debris_look(const Fx *fx, int index)
{
    return fx->debris_look[index];
}

void fx_observe_debris(Fx *fx, const Game *game)
{
    static const Tint present[4] = { TINT_GOLD, TINT_RED, TINT_GREEN,
                                     TINT_SNOW };
    static const Tint ice[2] = { TINT_ICE, TINT_SNOW };
    const float half = (float)TILE_SIZE / 2.0f;

    for (int i = 0; i < MAX_DEBRIS; i++) {
        const Debris *d = &game->debris.items[i];
        if (!d->active || d->age > NEW_DEBRIS_AGE) {
            continue;
        }
        /* A piece in its first tick is still inside the block it came from,
         * which says which wrapping it wore. */
        fx->debris_look[i] = (uint8_t)tile_variant(
            (int)floorf(d->pos.x / (float)TILE_SIZE),
            (int)floorf(d->pos.y / (float)TILE_SIZE), PRESENT_VARIANTS);
        if (d->piece_col != 0 || d->piece_row != 0) {
            continue;
        }
        if (d->source == DEBRIS_FROM_CANE) {
            /* A broken cane: red and white glints round the middle of it. */
            static const Tint candy[3] = { TINT_RED, TINT_SNOW, TINT_RED };
            const Vec2 middle = fx_vec2(d->pos.x + 2.0f, d->pos.y + 10.0f);
            fx_emit_burst(fx, PARTICLE_SPARKLE, candy, 3, middle, 9, 90.0f, 0.75f);
            fx_emit_dust(fx, fx_vec2(middle.x, middle.y + 8.0f), 2, 26.0f, 12.0f);
            continue;
        }
        const Vec2 centre = fx_vec2(d->pos.x + half - 2.0f, d->pos.y + half - 2.0f);
        if (d->tile == TILE_PRESENT) {
            const bool casket = game->params.theme == LEVEL_THEME_HALLS;          /* crystal breaks white and blue, not in ribbon colours */
            fx_emit_burst(fx, PARTICLE_SPARKLE, casket ? ice : present, casket ? 2 : 4, centre, 11, 95.0f,
                       0.85f);
        } else {
            fx_emit_burst(fx, PARTICLE_SPARKLE, ice, 2, centre, 6, 75.0f, 0.6f);
        }
        fx_emit_dust(fx, fx_vec2(centre.x, centre.y + 4.0f), 2, 26.0f, 12.0f);
    }
}
