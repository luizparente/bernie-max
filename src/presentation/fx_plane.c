/*
 * fx_plane.[ch] - The red biplane's effects (see fx_plane.h).
 */
#include "presentation/fx_plane.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"
#include "presentation/fx_emit.h"
#include "world/game_flight.h"
#include "world/game_takeoff.h"
#include "world/plane.h"

#define SMOKE_NEAR_PX  96.0f       /* the parked plane smokes while its tail is within this far of the screen */

float fx_plane_wind(const Fx *fx, const Game *game)
{
    const float throttle = clampf(plane_throttle(&game->plane), -0.5f, 1.0f);
    const float gust = PLANE_SCARF_GUST * (0.6f * sinf(fx->time * 2.3f) + 0.4f * sinf(fx->time * 5.9f + 1.1f));
    return -(PLANE_SCARF_WIND + PLANE_SCARF_WIND_FAST * throttle + gust);
}

/* One puff at `at`, left behind: `push` is the way the plane itself is going, a little of which the smoke keeps, and `wash` how much faster the propeller blows it back. */
static void leave_smoke(Fx *fx, Vec2 at, Vec2 push, float wash)
{
    fx_emit(fx, PARTICLE_CONTRAIL, TINT_SNOW, at,
            fx_vec2(push.x * 0.05f - wash - rng_float(&fx->rng, PLANE_SMOKE_SPEED_MIN, PLANE_SMOKE_SPEED_MAX),
                    push.y * 0.2f - rng_float(&fx->rng, 0.0f, PLANE_SMOKE_RISE_MAX)),
            rng_float(&fx->rng, PLANE_SMOKE_LIFE_MIN, PLANE_SMOKE_LIFE_MAX));
}

void fx_observe_plane(Fx *fx, const Game *game)
{
    const bool aloft = game_flying(game) || game_takeoff_aboard(game);     /* the plane that moves: the sky's, or the lake's once it runs */
    const bool parked = game->params.theme == LEVEL_THEME_LAKE && !aloft;
    if (!aloft && !parked) {
        return;
    }
    const long tick = (long)lroundf(fx->time / TICK_DT);
    if (tick % PLANE_SMOKE_TICKS != 0) {
        return;
    }
    if (parked) {
        const Vec2 middle = plane_parked_middle(game->goal_col, game->goal_row);
        const Vec2 at = { middle.x + PLANE_SMOKE_DX, middle.y + PLANE_SMOKE_DY };
        if (at.x > game->camera.x - SMOKE_NEAR_PX && at.x < game->camera.x + (float)fx->view_w + SMOKE_NEAR_PX) {
            leave_smoke(fx, at, (Vec2){ 0.0f, 0.0f }, PLANE_PARKED_WASH);
        }
        return;
    }
    const Plane *plane = &game->plane;
    if (plane->state == PLANE_KNOCKED || plane->state == PLANE_AWAY) {
        return;                                                         /* (fx_plane_knock: black smoke, then nothing out of sight) */
    }
    leave_smoke(fx, plane_point(plane, PLANE_SMOKE_DX, PLANE_SMOKE_DY),
               (Vec2){ plane->speed + plane->vel.x, plane->vel.y }, 0.0f);
}
