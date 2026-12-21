/*
 * game_crows.[ch] - The Horseshoe Crows and the world (see game_crows.h).
 */
#include "world/game_crows.h"

#include "world/game_blows.h"
#include "world/game_fling.h"
#include "world/game_player.h"

static int strike_crows(void *field, Rect box, int dir)
{
    return crows_strike(field, box, dir);
}

void game_update_crows(Game *game)
{
    CrowField *field = &game->stables.crows;
    field->screen = game_fling_screen(game);
    crows_update(field, &game->map, body_rect(&game->player.body));
    game_apply_blows(game, strike_crows, field);
}

void game_shove_player_from_crows(Game *game)
{
    const CrowField *field = &game->stables.crows;
    const Rect him = body_rect(&game->player.body);
    int hit = crows_touching(field, him);
    float from_x = 0.0f;
    if (hit >= 0) {
        const Rect box = crow_rect(&field->items[hit]);
        from_x = box.x + box.w / 2.0f;
    } else {
        hit = crows_shoe_touching(field, him);
        if (hit < 0) {
            return;
        }
        from_x = field->items[hit].shoe.x;
    }
    (void)player_bump(&game->player, game_player_center_x(game) - from_x < 0.0f ? -1 : 1);
}
