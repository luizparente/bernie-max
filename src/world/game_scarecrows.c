/*
 * game_scarecrows.[ch] - The Straw Scarecrows and the world (see game_scarecrows.h).
 */
#include "world/game_scarecrows.h"

#include "world/game_blows.h"
#include "world/game_fling.h"
#include "world/game_player.h"

static int strike_scarecrows(void *field, Rect box, int dir)
{
    return scarecrows_strike(field, box, dir);
}

void game_update_scarecrows(Game *game)
{
    ScarecrowField *field = &game->stables.scarecrows;
    field->screen = game_fling_screen(game);
    scarecrows_update(field, &game->map, body_rect(&game->player.body));
    game_apply_blows(game, strike_scarecrows, field);
}

void game_shove_player_from_scarecrows(Game *game)
{
    const ScarecrowField *field = &game->stables.scarecrows;
    const int hit = scarecrows_touching(field, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Rect box = scarecrow_rect(&field->items[hit]);
    const float away = game_player_center_x(game) - (box.x + box.w / 2.0f);
    (void)player_bump(&game->player, away < 0.0f ? -1 : 1);
}
