/*
 * game_troopers.[ch] - The Frost Penguin Troopers and the world (see game_troopers.h).
 */
#include "world/game_troopers.h"

#include "world/game_blows.h"
#include "world/game_fling.h"
#include "world/game_player.h"

static int strike_troopers(void *field, Rect box, int dir)
{
    return troopers_strike(field, box, dir);
}

void game_update_troopers(Game *game)
{
    TrooperField *field = &game->falls.troopers;
    field->screen = game_fling_screen(game);
    troopers_update(field, &game->map, body_rect(&game->player.body));
    game_apply_blows(game, strike_troopers, field);
}

void game_shove_player_from_troopers(Game *game)
{
    const TrooperField *field = &game->falls.troopers;
    const int hit = troopers_touching(field, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Rect box = trooper_rect(&field->items[hit]);
    const float away = game_player_center_x(game) - (box.x + box.w / 2.0f);
    (void)player_bump(&game->player, away < 0.0f ? -1 : 1);
}
