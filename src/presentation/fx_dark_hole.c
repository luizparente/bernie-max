/*
 * fx_dark_hole.[ch] - See fx_dark_hole.h.
 */
#include "presentation/fx_dark_hole.h"

#include "core/config.h"
#include "presentation/fx_emit.h"
#include "world/game_dark_hole.h"

void fx_observe_dark_hole(Fx *fx, const Game *game)
{
    static const Tint ice[3] = { TINT_ICE, TINT_SNOW, TINT_ICE };
    if (!game_ends_in_dark_hole(game)) {
        return;
    }
    float left, width;
    game_dark_hole_span(game, &left, &width);
    const float floor_y = (float)(game->goal_row * TILE_SIZE);
    if (game_dark_hole_just_cracked(game)) {
        fx_emit_dust(fx, fx_vec2(left + width / 2.0f, floor_y), 10, width / 2.0f, 14.0f);
    }
    if (game_dark_hole_just_broke(game)) {
        for (int i = 0; i < 4; i++) {
            const Vec2 at = fx_vec2(left + width * (0.125f + 0.25f * (float)i), floor_y + 4.0f);
            fx_emit_burst(fx, PARTICLE_SHARD, ice, 3, at, 8, 120.0f, 0.9f);
            fx_emit_burst(fx, PARTICLE_PUFF, ice, 3, at, 3, 30.0f, 0.8f);
        }
    }
}
