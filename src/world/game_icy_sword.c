/*
 * game_icy_sword.[ch] - What the Icy Sword does to the world (see game_icy_sword.h).
 */
#include "world/game_icy_sword.h"

void game_update_icy_sword(Game *game)
{
    Rect blade;
    if (!player_sword_is_icy(&game->player) || !player_fist_rect(&game->player, &blade)) {
        return;
    }
    (void)penguins_freeze(&game->penguins, blade);
    (void)bats_freeze(&game->bats, blade);
    (void)gulls_freeze(&game->gulls, blade);
    (void)sealions_freeze(&game->sealions, blade);
    (void)burrowers_freeze(&game->burrowers, blade);
}
