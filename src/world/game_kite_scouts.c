/*
 * game_kite_scouts.[ch] - The Kite Scouts and the world (see game_kite_scouts.h).
 */
#include "world/game_kite_scouts.h"

#include "world/game_blows.h"
#include "world/game_fling.h"
#include "world/game_player.h"

static int strike_kites(void *field, Rect box, int dir)
{
    return kite_scouts_strike(field, box, dir);
}

void game_update_kite_scouts(Game *game)
{
    KiteScoutField *field = &game->fort.kites;
    field->screen = game_fling_screen(game);
    kite_scouts_update(field, &game->map, body_rect(&game->player.body));
    game_apply_blows(game, strike_kites, field);
}

void game_shove_player_from_kite_scouts(Game *game)
{
    KiteScoutField *field = &game->fort.kites;
    const Rect him = body_rect(&game->player.body);
    const int bomb = kite_bombs_touching(field, him);                   /* it bursts on him */
    if (bomb >= 0) {
        const Rect box = kite_bomb_rect(&field->bombs[bomb]);
        (void)player_bump(&game->player, game_player_center_x(game) < box.x + box.w / 2.0f ? -1 : 1);
        return;
    }
    const int hit = kite_scouts_touching(field, him);
    if (hit < 0) {
        return;
    }
    const Rect box = kite_scout_rect(&field->items[hit]);
    const float away = game_player_center_x(game) - (box.x + box.w / 2.0f);
    (void)player_bump(&game->player, away < 0.0f ? -1 : 1);
}
