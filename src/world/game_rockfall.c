/*
 * game_rockfall.[ch] - Abandoned Mine's falling rock and the world (see game_rockfall.h).
 */
#include "world/game_rockfall.h"

#include "world/game_player.h"

void game_update_rockfall(Game *game)
{
    const Body *body = &game->player.body;
    rockfall_update(&game->mine.rockfall, &game->map, (Vec2){ game_player_center_x(game), body->pos.y + body->size.y / 2.0f }, !game_player_down(game));
}

void game_shove_player_from_rockfall(Game *game)
{
    const RockfallField *field = &game->mine.rockfall;
    const int hit = rockfall_touching(field, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Rect box = rock_rect(&field->items[hit]);
    const float away = game_player_center_x(game) - (box.x + box.w / 2.0f);
    (void)player_bump(&game->player, away < 0.0f ? -1 : 1);
}
