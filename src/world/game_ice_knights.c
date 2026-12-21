/*
 * game_ice_knights.[ch] - The Ice Knights and the world (see game_ice_knights.h).
 */
#include "world/game_ice_knights.h"

#include "world/game_blows.h"
#include "world/game_fling.h"
#include "world/game_player.h"

static int strike_knights(void *field, Rect box, int dir)
{
    return ice_knights_strike(field, box, dir);
}

void game_update_ice_knights(Game *game)
{
    IceKnightField *field = &game->fort.knights;
    field->screen = game_fling_screen(game);
    ice_knights_update(field, &game->map, body_rect(&game->player.body));
    game_apply_blows(game, strike_knights, field);
}

void game_shove_player_from_ice_knights(Game *game)
{
    const IceKnightField *field = &game->fort.knights;
    const int hit = ice_knights_touching(field, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Rect box = ice_knight_rect(&field->items[hit]);
    const float away = game_player_center_x(game) - (box.x + box.w / 2.0f);
    (void)player_bump(&game->player, away < 0.0f ? -1 : 1);
}
