/*
 * game_gremlins.[ch] - The Coal Gremlins and the world (see game_gremlins.h).
 */
#include "world/game_gremlins.h"

#include "world/game_blows.h"
#include "world/game_fling.h"

static int strike_gremlins(void *field, Rect box, int dir)
{
    return gremlins_strike(field, box, dir);
}

void game_update_gremlins(Game *game)
{
    GremlinField *field = &game->mine.gremlins;
    field->screen = game_fling_screen(game);
    gremlins_update(field, &game->map);
    game_apply_blows(game, strike_gremlins, field);
}

void game_shove_player_from_gremlins(Game *game)
{
    const int hit = gremlins_touching(&game->mine.gremlins, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Rect box = gremlin_rect(&game->mine.gremlins.items[hit]);
    const float away = game->player.body.pos.x + game->player.body.size.x / 2.0f - (box.x + box.w / 2.0f);
    (void)player_bump(&game->player, away < 0.0f ? -1 : (away > 0.0f ? 1 : -game->mine.gremlins.items[hit].facing));
}
