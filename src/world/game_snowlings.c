/*
 * game_snowlings.[ch] - The Bucket-Helm Snowlings and the world (see game_snowlings.h).
 */
#include "world/game_snowlings.h"

#include "world/game_blows.h"
#include "world/game_fling.h"
#include "world/game_player.h"

static int strike_snowlings(void *field, Rect box, int dir)
{
    return snowlings_strike(field, box, dir);
}

void game_update_snowlings(Game *game)
{
    SnowlingField *field = &game->fort.snowlings;
    field->screen = game_fling_screen(game);
    snowlings_update(field, &game->map, body_rect(&game->player.body));
    game_apply_blows(game, strike_snowlings, field);
}

void game_shove_player_from_snowlings(Game *game)
{
    const SnowlingField *field = &game->fort.snowlings;
    const int hit = snowlings_touching(field, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Rect box = snowling_rect(&field->items[hit]);
    const float away = game_player_center_x(game) - (box.x + box.w / 2.0f);
    (void)player_bump(&game->player, away < 0.0f ? -1 : 1);
}
