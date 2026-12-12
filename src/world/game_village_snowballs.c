/*
 * game_village_snowballs.[ch] - Snowballs and thrown canes against the village's creatures (see game_village_snowballs.h).
 */
#include "world/game_village_snowballs.h"

void game_strike_village_with_projectiles(Game *game)
{
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *projectile = &game->projectiles.items[i];
        if (projectile->state != PROJECTILE_FLYING) {
            continue;
        }
        const Rect area = body_rect(&projectile->body);
        const int dir = projectile->body.vel.x < 0.0f ? -1 : 1;
        const int hits = grunts_strike(&game->grunts, area, dir) + snipers_strike(&game->snipers, area) + crushers_hit(&game->crushers, area, dir) +
                         tank_strike(&game->tank, area);
        if (hits > 0) {
            (void)projectile_spend(&game->projectiles, i, &game->debris);
        }
    }
}
