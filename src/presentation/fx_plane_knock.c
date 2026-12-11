/*
 * fx_plane_knock.[ch] - The plane knocked out of the sky (see fx_plane_knock.h).
 */
#include "presentation/fx_plane_knock.h"

#include "core/config.h"
#include "core/tuning.h"
#include "presentation/fx_emit.h"
#include "world/game_flight.h"
#include "world/plane.h"

#define SMOKE_EVERY_TICKS 2

void fx_observe_plane_knock(Fx *fx, const Game *game)
{
    if (!game_flying(game)) {
        return;
    }
    const Plane *plane = &game->plane;
    if (plane->events & PLANE_EVENT_KNOCKED) {
        static const Tint sparks[3] = { TINT_GOLD, TINT_SNOW, TINT_FLAME };
        static const Tint chips[2] = { TINT_RED, TINT_SOOT };
        fx_emit_burst(fx, PARTICLE_SPARKLE, sparks, 3, plane->pos, 16, 140.0f, 0.6f);
        fx_emit_burst(fx, PARTICLE_FLECK, chips, 2, plane->pos, 16, 120.0f, 0.9f);
        fx_emit_burst(fx, PARTICLE_SMOKE, chips + 1, 1, plane->pos, 5, 40.0f, 1.0f);
    }
    if (plane->state == PLANE_KNOCKED && (long)(plane->state_time / TICK_DT + 0.5f) % SMOKE_EVERY_TICKS == 0) {
        /* The engine burning: black smoke from the tail, left where it was made. */
        fx_emit(fx, PARTICLE_SMOKE, TINT_SOOT, plane_point(plane, PLANE_SMOKE_DX, PLANE_SMOKE_DY),
                fx_vec2(rng_float(&fx->rng, -20.0f, 4.0f), rng_float(&fx->rng, -26.0f, -6.0f)), rng_float(&fx->rng, 0.9f, 1.3f));
    }
    if (plane->events & PLANE_EVENT_BACK) {
        static const Tint glints[3] = { TINT_SNOW, TINT_GOLD, TINT_ICE };
        fx_emit_burst(fx, PARTICLE_SPARKLE, glints, 3, (Vec2){ plane->scroll + 4.0f, plane->pos.y }, 14, 90.0f, 0.7f);
    }
}
