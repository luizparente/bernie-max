/*
 * fx_warps.[ch] - The workshop's toy-chute warps: a puff and a glint down the pipe he drops into, and a spout of puffs and sparkles out of the one he comes out of. (see fx_warps.h)
 */
#include "presentation/fx_warps.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

void fx_observe_warps(Fx *fx, const Game *game)
{
    static const Tint steam[3] = { TINT_SNOW, TINT_GOLD, TINT_SNOW };
    for (int i = 0; i < MAX_WARPS; i++) {
        const Warp *warp = &game->workshop.warps.items[i];
        if (warp->events & WARP_EVENT_ENTER) {
            fx_emit_burst(fx, PARTICLE_PUFF, steam, 3, (Vec2){ warp->in.x, warp->in.y - (float)(warp->secret ? 0 : WARP_PIPE_ROWS * TILE_SIZE) }, 5, 24.0f, 0.5f);
        }
        if (warp->events & WARP_EVENT_EXIT) {
            const Vec2 mouth = { warp->out.x, warp->out.y - (float)(WARP_PIPE_ROWS * TILE_SIZE) };
            fx_emit_burst(fx, PARTICLE_PUFF, steam, 3, mouth, 6, 40.0f, 0.7f);
            fx_emit_burst(fx, PARTICLE_SPARKLE, steam, 3, mouth, 8, 60.0f, 0.6f);
        }
    }
}
