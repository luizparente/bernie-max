/*
 * game_scuttlers.[ch] - The Barnacle Scuttlers and the world (see game_scuttlers.h).
 */
#include "world/game_scuttlers.h"

#include "world/game_blows.h"
#include "world/game_fling.h"
#include "world/game_player.h"

static int strike_scuttlers(void *field, Rect box, int dir)
{
    return scuttlers_strike(field, box, dir);
}

void game_update_scuttlers(Game *game)
{
    ScuttlerField *field = &game->wreck.scuttlers;
    field->screen = game_fling_screen(game);
    scuttlers_update(field, &game->map, &game->wreck.listing, body_rect(&game->player.body));
    game_apply_blows(game, strike_scuttlers, field);
}

void game_shove_player_from_scuttlers(Game *game)
{
    const ScuttlerField *field = &game->wreck.scuttlers;
    const int hit = scuttlers_touching(field, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Rect box = scuttler_rect(&field->items[hit]);
    const float away = game_player_center_x(game) - (box.x + box.w / 2.0f);
    (void)player_bump(&game->player, away < 0.0f ? -1 : 1);
}
