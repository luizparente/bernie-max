/*
 * game_brutes.[ch] - The Stable Hand Brutes and the world (see game_brutes.h).
 */
#include "world/game_brutes.h"

#include "world/game_blows.h"
#include "world/game_fling.h"
#include "world/game_player.h"

static int strike_brutes(void *field, Rect box, int dir)
{
    return brutes_strike(field, box, dir);
}

void game_update_brutes(Game *game)
{
    BruteField *field = &game->stables.brutes;
    field->screen = game_fling_screen(game);
    brutes_update(field, &game->map, body_rect(&game->player.body));
    game_apply_blows(game, strike_brutes, field);
}

void game_shove_player_from_brutes(Game *game)
{
    const BruteField *field = &game->stables.brutes;
    const Rect him = body_rect(&game->player.body);
    int hit = brutes_touching(field, him);
    if (hit < 0) {
        hit = brutes_hooking(field, him);                                       /* the hook's arc reaches farther than its body */
    }
    if (hit < 0) {
        return;
    }
    const Rect box = brute_rect(&field->items[hit]);
    const float away = game_player_center_x(game) - (box.x + box.w / 2.0f);
    (void)player_bump(&game->player, away < 0.0f ? -1 : 1);
}
