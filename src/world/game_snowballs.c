/*
 * game_snowballs.[ch] - Snowballs: bursting on the boomerang and hurting
 *   Bernie.
 */
#include "player/player_shield.h"
#include "world/game_snowballs.h"

void game_burst_snowballs_with_boomerang(Game *game)
{
    if (!game->player.boomerang.flying) {
        return;
    }
    int dir;
    while (projectile_strike(&game->foe_balls,
                             boomerang_rect(&game->player.boomerang),
                             &game->debris, &dir)) {
    }
}

void game_hit_player_with_snowballs(Game *game)
{
    int dir;
    if (projectile_strike(&game->foe_balls, body_rect(&game->player.body),
                          &game->debris, &dir)) {
        (void)player_bump_projectile(&game->player, dir);       /* a raised Holly Shield glances it off */
    }
}
