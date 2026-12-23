/*
 * game_cuckoos.[ch] - See game_cuckoos.h.
 */
#include "world/game_cuckoos.h"

#include "world/game_blows.h"
#include "world/game_fling.h"
#include "world/game_player.h"

static int strike_cuckoos(void *field, Rect box, int dir)
{
    return cuckoos_strike(field, box, dir);
}

void game_update_cuckoos(Game *game)
{
    CuckooField *field = &game->clocktower.cuckoos;
    field->screen = game_fling_screen(game);
    cuckoos_update(field, body_rect(&game->player.body));
    game_apply_blows(game, strike_cuckoos, field);
}

void game_shove_player_from_cuckoos(Game *game)
{
    const CuckooField *field = &game->clocktower.cuckoos;
    const int hit = cuckoos_touching(field, body_rect(&game->player.body));
    if (hit >= 0) {
        const Body *body = &field->items[hit].body;
        (void)player_bump(&game->player, game_player_center_x(game) < body->pos.x + body->size.x / 2.0f ? -1 : 1);
    }
}
