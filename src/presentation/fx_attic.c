/*
 * fx_attic.[ch] - The workshop's hidden loft: dust shaken out as the hatch swings open. (see fx_attic.h)
 */
#include "presentation/fx_attic.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

void fx_observe_attic(Fx *fx, const Game *game)
{
    static const Tint dust[3] = { TINT_SNOW, TINT_GOLD, TINT_SNOW };
    const Attic *attic = &game->workshop.attic;
    if (attic->present && (attic->events & ATTIC_EVENT_OPEN)) {
        fx_emit_burst(fx, PARTICLE_PUFF, dust, 3, (Vec2){ (float)(attic->hatch_col * TILE_SIZE) + 8.0f, (float)(attic->hatch_row * TILE_SIZE) + 8.0f }, 8, 26.0f, 0.8f);
    }
}
