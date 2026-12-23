/*
 * game_glass_sentinels.[ch] - See game_glass_sentinels.h.
 */
#include "world/game_glass_sentinels.h"

#include "world/game_blows.h"
#include "world/game_fling.h"

static int strike(void *field, Rect box, int dir)
{
    return glass_sentinels_strike(field, box, dir);
}

void game_update_glass_sentinels(Game *game)
{
    GlassSentinelField *field = &game->halls.sentinels;
    field->screen = game_fling_screen(game);
    glass_sentinels_update(field, &game->map, body_rect(&game->player.body));
    game_apply_blows(game, strike, field);
}

void game_shove_player_from_glass_sentinels(Game *game)
{
    int push = 1;
    if (glass_sentinels_touching(&game->halls.sentinels, body_rect(&game->player.body), &push) >= 0) {
        (void)player_bump(&game->player, push);
    }
}
