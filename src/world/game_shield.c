/*
 * game_shield.[ch] - The Holly Shield and the world (see game_shield.h).
 */
#include "world/game_shield.h"

#include "player/player_punch.h"
#include "player/player_shield.h"
#include "world/debris.h"

#define MAX_SMASHED 6

void game_update_shield(Game *game)
{
    Player *player = &game->player;
    if (player_shield_blocks(player, -(int)player->facing)) {            /* raised or dashing: the face of the shield breaks a present it is pressed to, as the fist does (the user, 2026-12-20) */
        (void)player_break_tiles(&game->map, player_shield_bash_rect(player), &game->debris);
    }
    if (!player_shield_dashing(player)) {
        return;
    }
    TileCell broken[MAX_SMASHED];
    const int count = tilemap_smash_cracked_in_rect(&game->map, player_shield_bash_rect(player), broken, MAX_SMASHED);
    for (int i = 0; i < count && i < MAX_SMASHED; i++) {
        (void)debris_burst_tile(&game->debris, broken[i].col, broken[i].row, broken[i].type);
    }
    if (count > 0) {
        player->shield_events |= SHIELD_EVENT_SMASH;
    }
}
