/*
 * game_cogs.[ch] - The wall gears and the world (see game_cogs.h).
 */
#include "world/game_cogs.h"

#include "world/game_player.h"

void game_update_cogs(Game *game)
{
    cogs_update(&game->workshop.cogs);
}

void game_shove_player_from_cogs(Game *game)
{
    const int hit = cogs_touching(&game->workshop.cogs, body_rect(&game->player.body));
    if (hit >= 0) {
        (void)player_bump(&game->player, game_player_center_x(game) < game->workshop.cogs.items[hit].centre.x ? -1 : 1);
    }
}
