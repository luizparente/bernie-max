/*
 * game_cog_beetles.[ch] - See game_cog_beetles.h.
 */
#include "world/game_cog_beetles.h"

#include "world/game_blows.h"
#include "world/game_fling.h"
#include "world/game_player.h"

static int strike_beetles(void *field, Rect box, int dir)
{
    return cog_beetles_strike(field, box, dir);
}

void game_update_cog_beetles(Game *game)
{
    CogBeetleField *field = &game->clocktower.beetles;
    field->screen = game_fling_screen(game);
    cog_beetles_update(field, &game->map, &game->clocktower.machines, body_rect(&game->player.body));
    game_apply_blows(game, strike_beetles, field);
}

void game_shove_player_from_cog_beetles(Game *game)
{
    const CogBeetleField *field = &game->clocktower.beetles;
    const int hit = cog_beetles_touching(field, body_rect(&game->player.body));
    if (hit >= 0) {
        const Body *body = &field->items[hit].body;
        (void)player_bump(&game->player, game_player_center_x(game) < body->pos.x + body->size.x / 2.0f ? -1 : 1);
    }
}
