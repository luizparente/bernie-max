/*
 * game_lake_snowballs.[ch] - Snowballs and thrown canes against Glimmer Lake's creatures (see game_lake_snowballs.h).
 */
#include "world/game_lake_snowballs.h"

void game_strike_lake_with_projectiles(Game *game)
{
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *projectile = &game->projectiles.items[i];
        if (projectile->state != PROJECTILE_FLYING) {
            continue;
        }
        const Rect area = body_rect(&projectile->body);
        const int dir = projectile->body.vel.x < 0.0f ? -1 : 1;
        const int hits = gulls_strike(&game->gulls, area, dir) +
                         sealions_strike(&game->sealions, area, dir);
        if (hits > 0) {
            (void)projectile_spend(&game->projectiles, i, &game->debris);
        }
    }
}
