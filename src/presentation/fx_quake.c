/*
 * fx_quake.c - The mine shaking (see fx_quake.h).
 */
#include "presentation/fx_quake.h"

#include "core/config.h"
#include "core/tuning.h"
#include "presentation/fx_emit.h"
#include "world/game_player.h"

#define GRIT_PER_HEAVE   14

static void rain(Fx *fx, const Game *game, int count, ParticleKind kind, float strength)
{
    static const Tint dirt[3] = { TINT_DIRT, TINT_COCOA, TINT_SNOW };
    for (int i = 0; i < count; i++) {
        const float x = game->camera.x + rng_float(&fx->rng, 0.0f, (float)fx->view_w);
        fx_emit(fx, kind, dirt[i % 3], fx_vec2(x, (float)(CAVE_ROOF_ROWS * TILE_SIZE) + rng_float(&fx->rng, 0.0f, 6.0f)),
                fx_vec2(rng_float(&fx->rng, -14.0f, 14.0f), rng_float(&fx->rng, 10.0f, 40.0f) * (0.5f + strength)), rng_float(&fx->rng, 0.5f, 1.1f));
    }
}

void fx_observe_quake(Fx *fx, const Game *game)
{
    const float strength = quake_strength(&game->quake);
    if (strength <= 0.0f) {
        return;
    }
    rain(fx, game, 1 + (int)(strength * 2.0f), PARTICLE_FLECK, strength);                  /* grit, every tick */
    if (((int)(game->quake.t * (float)TICKS_PER_SECOND) % 5) == 0) {
        rain(fx, game, 1, PARTICLE_PUFF, strength);                                         /* and now and then a cloud of dust */
    }
    if (game->quake.events & QUAKE_EVENT_HEAVE) {
        rain(fx, game, GRIT_PER_HEAVE, PARTICLE_FLECK, strength);
        if (!game_player_down(game)) {
            fx_emit_dust(fx, fx_player_feet(&game->player), 3, 30.0f, 14.0f);               /* kicked up under him */
        }
    }
}
