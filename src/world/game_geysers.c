/*
 * game_geysers.[ch] - The freezing geysers and the world (see game_geysers.h).
 */
#include "world/game_geysers.h"

#include "world/game_player.h"

void game_update_geysers(Game *game)
{
    geysers_update(&game->falls.geysers);
}

void game_shove_player_from_geysers(Game *game)
{
    const GeyserField *field = &game->falls.geysers;
    const int hit = geysers_touching(field, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const float away = game_player_center_x(game) - field->items[hit].x;
    (void)player_bump(&game->player, away < 0.0f ? -1 : 1);
}
