/*
 * game_wind.[ch] - The wind and the people it blows on (see game_wind.h).
 */
#include "world/game_wind.h"

#include "core/config.h"
#include "core/mathutil.h"
#include "world/game_player.h"

static void blow_on(const Game *game, Player *who)
{
    const float x = who->body.pos.x + who->body.size.x / 2.0f;
    who->wind_push = wind_push_at(&game->pass.wind, x);
    who->in_drift = drifts_at(&game->pass.drifts, x) && who->on_ground;
}

void game_update_wind(Game *game)
{
    if (!game->pass.present) {
        return;
    }
    Wind *wind = &game->pass.wind;
    const float to_pole = ((float)game->goal_col * (float)TILE_SIZE - game_player_center_x(game)) / (float)(WIND_FAR_EDGE_COLS * TILE_SIZE);
    wind_set_fade(wind, clampf(to_pole, 0.0f, 1.0f));
    wind_update(wind);
    blow_on(game, &game->player);
    if (game->claire.present) {
        blow_on(game, &game->claire.player);
    }
}
