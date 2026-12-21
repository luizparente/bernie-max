/*
 * game_fort.[ch] - The Snow Fort as a whole (see game_fort.h).
 */
#include "world/game_fort.h"

#include "world/game_catapults.h"
#include "world/game_drawbridges.h"
#include "world/game_ice_knights.h"
#include "world/game_icicles.h"
#include "world/game_kite_scouts.h"
#include "world/game_portcullises.h"
#include "world/game_snowlings.h"

void game_update_fort(Game *game)
{
    if (!game->fort.present) {
        return;
    }
    game_update_snowlings(game);
    game_update_kite_scouts(game);
    game_update_ice_knights(game);
    game_update_icicle_field(game, &game->fort.icicles);
    game_update_drawbridges(game);
    game_update_portcullises(game);
    game_update_catapults(game);
}

void game_shove_player_from_fort(Game *game)
{
    if (!game->fort.present) {
        return;
    }
    game_shove_player_from_snowlings(game);
    game_shove_player_from_kite_scouts(game);
    game_shove_player_from_ice_knights(game);
    game_shove_player_from_icicle_field(game, &game->fort.icicles);
    game_shove_player_from_catapults(game);
}

void game_strike_fort_with_projectiles(Game *game)
{
    if (!game->fort.present) {
        return;
    }
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *projectile = &game->projectiles.items[i];
        if (projectile->state != PROJECTILE_FLYING) {
            continue;
        }
        const Rect area = body_rect(&projectile->body);
        const int dir = projectile->body.vel.x < 0.0f ? -1 : 1;
        const int hits = snowlings_strike(&game->fort.snowlings, area, dir) + kite_scouts_strike(&game->fort.kites, area, dir) +
                         ice_knights_strike(&game->fort.knights, area, dir);
        if (hits > 0) {
            (void)projectile_spend(&game->projectiles, i, &game->debris);
        }
    }
}
