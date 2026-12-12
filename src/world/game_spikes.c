/*
 * game_spikes.[ch] - The rock-candy spikes and the world (see game_spikes.h).
 */
#include "world/game_spikes.h"

#include "world/game_player.h"

void game_update_spikes(Game *game)
{
    spikes_update(&game->spikes);
}

void game_shove_player_from_spikes(Game *game)
{
    const int hit = spikes_touching(&game->spikes, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Rect cluster = spike_rect(&game->spikes.items[hit]);
    (void)player_bump(&game->player, game_player_center_x(game) < cluster.x + cluster.w / 2.0f ? -1 : 1);
}
