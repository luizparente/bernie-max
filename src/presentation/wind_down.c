/*
 * wind_down.[ch] - The machinery winding down (see wind_down.h).
 */
#include "presentation/wind_down.h"

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"

static float since_clear(const Game *game)
{
    return game->params.theme == LEVEL_THEME_WORKSHOP && game->clear_ticks > 0 ? (float)game->clear_ticks * TICK_DT : 0.0f;
}

float workshop_wind(const Game *game)
{
    const float u = clampf(since_clear(game) / WORKSHOP_WIND_DOWN_SECONDS, 0.0f, 1.0f);
    return (1.0f - u) * (1.0f - u);
}

float workshop_motion_time(const Game *game, float time)
{
    const float gone = since_clear(game);
    const float u = clampf(gone / WORKSHOP_WIND_DOWN_SECONDS, 0.0f, 1.0f);
    const float coasted = WORKSHOP_WIND_DOWN_SECONDS / 3.0f * (1.0f - (1.0f - u) * (1.0f - u) * (1.0f - u));     /* the integral of the wind: how far it turned while slowing */
    return time - gone + coasted;
}
