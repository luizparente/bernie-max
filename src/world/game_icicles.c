/*
 * game_icicles.[ch] - The icicle clusters and the world (see game_icicles.h).
 */
#include "world/game_icicles.h"

#include "world/game_player.h"

void game_update_icicles(Game *game)
{
    icicles_update(&game->pass.icicles, &game->map, game_player_center_x(game));
}

void game_shove_player_from_icicles(Game *game)
{
    const IcicleField *field = &game->pass.icicles;
    const int hit = icicles_touching(field, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const float away = game_player_center_x(game) - field->items[hit].x;
    (void)player_bump(&game->player, away < 0.0f ? -1 : 1);
}
