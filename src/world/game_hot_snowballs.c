/*
 * game_hot_snowballs.[ch] - A thrown snowball or candy cane strikes the springs' creatures (see game_hot_snowballs.h).
 */
#include "world/game_hot_snowballs.h"


void game_strike_hotsprings_with_projectiles(Game *game)
{
    if (!game->hotsprings.present) {
        return;
    }
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *projectile = &game->projectiles.items[i];
        if (projectile->state != PROJECTILE_FLYING) {
            continue;
        }
        const Rect area = body_rect(&projectile->body);
        const int dir = projectile->body.vel.x < 0.0f ? -1 : 1;
        const int hits = steam_macaques_strike(&game->hotsprings.macaques, area, dir) +
                         kettle_wisps_strike(&game->hotsprings.wisps, area, dir) +
                         geyser_toads_strike(&game->hotsprings.toads, area, dir);
        if (hits > 0) {
            (void)projectile_spend(&game->projectiles, i, &game->debris);
        }
    }
}
