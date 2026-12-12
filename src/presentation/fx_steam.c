/*
 * fx_steam.[ch] - The workshop's steam vents (see fx_steam.h).
 */
#include "presentation/fx_steam.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

void fx_observe_steam(Fx *fx, const Game *game)
{
    static const Tint white[3] = { TINT_SNOW, TINT_SNOW, TINT_ICE };
    for (int i = 0; i < MAX_STEAMS; i++) {
        const Steam *steam = &game->workshop.steams.items[i];
        if (!steam->active) {
            continue;
        }
        const int tick = (int)(steam->phase / TICK_DT);
        const SteamState state = steam_state(steam);
        if (state == STEAM_HISS && tick % 5 == 0) {
            fx_emit_burst(fx, PARTICLE_BREATH, white, 3, fx_vec2(steam->base.x, steam->base.y - 3.0f), 1, 22.0f, 0.5f);
        } else if (state == STEAM_BURST && tick % 2 == 0) {
            const float rise = (float)((tick / 2) % STEAM_JET_ROWS) * (float)TILE_SIZE;
            fx_emit_burst(fx, PARTICLE_PUFF, white, 3, fx_vec2(steam->base.x, steam->base.y - rise - 6.0f), 2, 30.0f, 0.6f);
        } else if (state == STEAM_SHUT && tick % 24 == 0) {
            fx_emit_burst(fx, PARTICLE_BREATH, white, 3, fx_vec2(steam->base.x, steam->base.y - 3.0f), 1, 8.0f, 0.4f);      /* a thin wisp: it is shut */
        }
    }
}
