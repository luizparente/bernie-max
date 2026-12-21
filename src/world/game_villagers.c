/*
 * game_villagers.[ch] - The trapped gingerbread folk and the world (see game_villagers.h).
 */
#include "world/game_villagers.h"

#include "world/game_player.h"
#include "world/game_item_blow.h"

/* The workshop's elves are in toy-crate cages, and Blizzard Pass's travelers in blocks of ice, and Abandoned Mine's miners behind rubble, that any blow opens: the fist, the boomerang, the fireball, the Yo-Yo (only the Pop Cannon's swirl frees the village's). */
static void open_cages(Game *game)
{
    VillagerField *villagers = &game->villagers;
    Rect fist;
    if (player_fist_rect(&game->player, &fist) && !player_sword_is_icy(&game->player)) {
        (void)villagers_swirl(villagers, fist);
    }
    if (game->player.has_boomerang && game->player.boomerang.flying) {
        (void)villagers_swirl(villagers, boomerang_rect(&game->player.boomerang));
    }
    if (fireball_flying(&game->fireball) && villagers_swirl(villagers, fireball_rect(&game->fireball)) > 0) {
        game->fireball.events |= FIREBALL_EVENT_STRUCK;
    }
    Rect blow;
    int blow_dir;
    if (game_item_blow(game, &blow, &blow_dir)) {
        if (villagers_swirl(villagers, blow) > 0) {
            game_item_landed(game);
        }
    }
}

void game_update_villagers(Game *game)
{
    VillagerField *villagers = &game->villagers;
    villagers_update(villagers);
    if (fireball_flying(&game->fireball) && game->fireball.kind == FIREBALL_SWIRL && villagers_swirl(villagers, fireball_rect(&game->fireball)) > 0) {
        game->fireball.events |= FIREBALL_EVENT_STRUCK;
    }
    if (game->params.theme == LEVEL_THEME_WORKSHOP || game->pass.present || game->wreck.present || game->mine.present || game->fort.present || game->stables.present || game->falls.present) {
        open_cages(game);
    }
    if (villagers_all_freed(villagers) && !villagers->rewarded) {
        villagers->rewarded = true;
        villagers->reward_event = true;
        const Rect body = body_rect(&game->player.body);
        for (int i = 0; i < VILLAGER_REWARD_BURSTS; i++) {          /* a shower of coins over him */
            const float across = ((float)i / (float)(VILLAGER_REWARD_BURSTS - 1) - 0.5f) * 2.0f * VILLAGER_REWARD_SPREAD_PX;
            const Vec2 start = coins_free_centre(&game->map, (Vec2){ body.x + body.w / 2.0f + across, body.y - 30.0f }, body.y);      /* (in a low gallery the ceiling is nearer than 30 px) */
            (void)coins_burst(&game->coins, start);
        }
    }
}
