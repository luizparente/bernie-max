/*
 * game_hot_hazards.[ch] - The springs' hazards as a rule (see game_hot_hazards.h).
 */
#include "world/game_hot_hazards.h"

#include "world/game_icicles.h"
#include "world/game_player.h"

void game_update_hot_hazards(Game *game)
{
    Hotsprings *hot = &game->hotsprings;
    geysers_update(&hot->geysers);
    steams_update(&hot->vents);
    spikes_update(&hot->spikes);
    game_update_icicle_field(game, &hot->drips);
}

static void shove_from(Game *game, float from_x)
{
    (void)player_bump(&game->player, game_player_center_x(game) < from_x ? -1 : 1);
}

void game_shove_player_from_hot_hazards(Game *game)
{
    Hotsprings *hot = &game->hotsprings;
    const Rect him = body_rect(&game->player.body);
    const int geyser = geysers_touching(&hot->geysers, him);
    if (geyser >= 0) {
        shove_from(game, hot->geysers.items[geyser].x);
    }
    const int vent = steams_touching(&hot->vents, him);
    if (vent >= 0) {
        shove_from(game, hot->vents.items[vent].base.x);
    }
    const int spike = spikes_touching(&hot->spikes, him);
    if (spike >= 0) {
        const Rect cluster = spike_rect(&hot->spikes.items[spike]);
        shove_from(game, cluster.x + cluster.w / 2.0f);
    }
    game_shove_player_from_icicle_field(game, &hot->drips);
}
