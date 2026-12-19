/*
 * game_swoopers.[ch] - The Gravebat Swoopers and the world (see game_swoopers.h).
 */
#include "world/game_swoopers.h"

#include "world/game_blows.h"
#include "world/game_fling.h"
#include "world/game_player.h"

static int strike_swoopers(void *field, Rect box, int dir)
{
    return swoopers_strike(field, box, dir);
}

void game_update_swoopers(Game *game)
{
    SwooperField *field = &game->mine.swoopers;
    field->screen = game_fling_screen(game);
    const Body *body = &game->player.body;
    swoopers_update(field, &game->map, (Vec2){ game_player_center_x(game), body->pos.y + body->size.y / 2.0f }, !game_player_down(game));
    game_apply_blows(game, strike_swoopers, field);
}

void game_shove_player_from_swoopers(Game *game)
{
    const int hit = swoopers_touching(&game->mine.swoopers, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Rect box = swooper_rect(&game->mine.swoopers.items[hit]);
    const float away = game_player_center_x(game) - (box.x + box.w / 2.0f);
    (void)player_bump(&game->player, away < 0.0f ? -1 : 1);
}
