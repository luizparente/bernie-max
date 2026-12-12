/*
 * game_machines.[ch] - The workshop's machines and the world (see game_machines.h).
 */
#include "world/game_machines.h"

#include "world/game_player.h"

void game_update_machines(Game *game)
{
    steams_update(&game->workshop.steams);
    presses_update(&game->workshop.presses);
}

void game_shove_player_from_machines(Game *game)
{
    const Rect body = body_rect(&game->player.body);
    const int jet = steams_touching(&game->workshop.steams, body);
    if (jet >= 0) {
        (void)player_bump(&game->player, game_player_center_x(game) < game->workshop.steams.items[jet].base.x ? -1 : 1);
        return;
    }
    const int plate = presses_touching(&game->workshop.presses, body);
    if (plate >= 0) {
        (void)player_bump(&game->player, game_player_center_x(game) < game->workshop.presses.items[plate].base.x ? -1 : 1);
    }
}
