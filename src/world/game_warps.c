/*
 * game_warps.[ch] - The toy-chute warps and the world (see game_warps.h).
 */
#include "world/game_warps.h"

#include "world/game_player.h"

void game_update_warps(Game *game)
{
    WarpField *warps = &game->workshop.warps;
    warps_update(warps);
    if (game->warp_landed) {
        warps->items[game->warp_index].events |= WARP_EVENT_EXIT;
        warps->items[game->warp_index].out_glow = WARP_GLOW_TIME;
        game->warp_landed = false;
    }
    const Player *player = &game->player;
    if (game->warp_requested || !player->on_ground || !player->ducking || player->climbing) {
        return;
    }
    const int index = warps_standing_on(warps, body_rect(&player->body));
    if (index >= 0) {
        game->warp_requested = true;
        game->warp_index = index;
        warps->items[index].events |= WARP_EVENT_ENTER;
        warps->items[index].in_glow = WARP_GLOW_TIME;
    }
}

bool game_warp_arrive(Game *game)
{
    if (!game->warp_requested) {
        return false;
    }
    const Vec2 arrival = warp_arrival(&game->workshop.warps.items[game->warp_index]);
    const Vec2 spawn = game->spawn;
    game_place_player(game, arrival, game->player.facing);
    game->spawn = spawn;                                                               /* (where the level began is where it began) */
    for (int i = 0; i < WARP_COINS; i++) {
        (void)coins_burst(&game->coins, (Vec2){ arrival.x + ((float)i - (float)(WARP_COINS - 1) / 2.0f) * 6.0f, arrival.y - 6.0f });
    }
    game->warp_requested = false;
    game->warp_landed = true;
    game->room_entries++;
    return true;
}
