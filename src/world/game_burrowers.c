/*
 * game_burrowers.[ch] - The worms in the floor and the world.
 */
#include "world/game_burrowers.h"

#include <stddef.h>
#include "world/game_item_blow.h"
#include "world/game_recoil.h"

#include "world/game_claire.h"
#include "world/game_player.h"

void game_update_burrowers(Game *game, Vec2 feet)
{
    burrowers_update(&game->burrowers, feet, game->player.on_ground);

    Rect fist;
    if (player_fist_rect(&game->player, &fist) && !player_sword_is_icy(&game->player)) {
        if (burrowers_strike(&game->burrowers, fist) > 0) {
            game_recoil_from_blow(game);                                /* he bounces: every hit is felt */
        }
    }
    Rect her_fist;
    if (game_claire_fist(game, &her_fist, NULL)) {                  /* his sister's fist, the same blow */
        (void)burrowers_strike(&game->burrowers, her_fist);
    }
    if (game->player.has_boomerang && game->player.boomerang.flying) {
        (void)burrowers_strike(&game->burrowers, boomerang_rect(&game->player.boomerang));
    }
    if (fireball_flying(&game->fireball) &&
        burrowers_strike(&game->burrowers, fireball_rect(&game->fireball)) > 0) {
        game->fireball.events |= FIREBALL_EVENT_STRUCK;
    }

    Rect blow;
    int blow_dir;
    if (game_item_blow(game, &blow, &blow_dir) && burrowers_strike(&game->burrowers, blow) > 0) {
        game_item_landed(game);
    }
}

void game_shove_player_from_burrowers(Game *game)
{
    const int hit = burrowers_touching(&game->burrowers, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Burrower *burrower = &game->burrowers.items[hit];
    const float away = game_player_center_x(game) - burrower->spot.x;
    (void)player_bump(&game->player, away < 0.0f ? -1 : (away > 0.0f ? 1 : -burrower->facing));
}
