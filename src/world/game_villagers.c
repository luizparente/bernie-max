/*
 * game_villagers.[ch] - The trapped gingerbread folk and the world (see game_villagers.h).
 */
#include "world/game_villagers.h"

#include "world/game_player.h"

void game_update_villagers(Game *game)
{
    VillagerField *villagers = &game->villagers;
    villagers_update(villagers);
    if (fireball_flying(&game->fireball) && game->fireball.kind == FIREBALL_SWIRL && villagers_swirl(villagers, fireball_rect(&game->fireball)) > 0) {
        game->fireball.events |= FIREBALL_EVENT_STRUCK;
    }
    if (villagers_all_freed(villagers) && !villagers->rewarded) {
        villagers->rewarded = true;
        villagers->reward_event = true;
        const Rect body = body_rect(&game->player.body);
        for (int i = 0; i < VILLAGER_REWARD_BURSTS; i++) {          /* a shower of coins over him */
            const float across = ((float)i / (float)(VILLAGER_REWARD_BURSTS - 1) - 0.5f) * 2.0f * VILLAGER_REWARD_SPREAD_PX;
            (void)coins_burst(&game->coins, (Vec2){ body.x + body.w / 2.0f + across, body.y - 30.0f });
        }
    }
}
