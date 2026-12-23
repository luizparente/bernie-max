/*
 * game_hotsprings.[ch] - The Hot Springs as a whole (see game_hotsprings.h).
 */
#include "world/game_hotsprings.h"

#include "world/game_hot_creatures.h"
#include "world/game_hot_hazards.h"
#include "world/game_hot_scenery.h"
#include "world/game_warps.h"

void game_update_hotsprings(Game *game)
{
    game->hotsprings.events &= (uint8_t)(HOT_EVENT_GUST | HOT_EVENT_GUST_WIDE | HOT_EVENT_GLIDE | HOT_EVENT_CURTAIN);    /* (the fan's, set earlier this tick) */
    if (!game->hotsprings.present) {
        return;
    }
    game_update_hot_creatures(game);
    game_update_hot_hazards(game);
    game_update_hot_scenery(game);
    game_update_warps(game);                                 /* the bamboo-pipe tunnels to the coin room */
}

void game_shove_player_from_hotsprings(Game *game)
{
    if (!game->hotsprings.present) {
        return;
    }
    game_shove_player_from_hot_creatures(game);
    game_shove_player_from_hot_hazards(game);
}
