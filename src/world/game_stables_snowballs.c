/*
 * game_stables_snowballs.[ch] - Snowballs and thrown canes against the stables' creatures (see game_stables_snowballs.h).
 */
#include "world/game_stables_snowballs.h"

void game_strike_stables_with_projectiles(Game *game)
{
    if (!game->stables.present) {
        return;
    }
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *projectile = &game->projectiles.items[i];
        if (projectile->state != PROJECTILE_FLYING) {
            continue;
        }
        const Rect area = body_rect(&projectile->body);
        const int dir = projectile->body.vel.x < 0.0f ? -1 : 1;
        const int hits = scarecrows_strike(&game->stables.scarecrows, area, dir) + crows_strike(&game->stables.crows, area, dir) +
                         brutes_strike(&game->stables.brutes, area, dir);
        if (hits > 0) {
            (void)projectile_spend(&game->projectiles, i, &game->debris);
        }
    }
}
