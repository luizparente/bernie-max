/*
 * game_clocktower_snowballs.[ch] - See game_clocktower_snowballs.h.
 */
#include "world/game_clocktower_snowballs.h"

#include "core/config.h"

void game_strike_clocktower_with_projectiles(Game *game)
{
    Clocktower *tower = &game->clocktower;
    if (!tower->present) {
        return;
    }
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *projectile = &game->projectiles.items[i];
        if (projectile->state != PROJECTILE_FLYING) {
            continue;
        }
        const Rect area = body_rect(&projectile->body);
        const int dir = projectile->body.vel.x < 0.0f ? -1 : 1;
        const int hits = cog_beetles_strike(&tower->beetles, area, dir) +
                         cuckoos_strike(&tower->cuckoos, area, dir) +
                         gargoyles_strike(&tower->gargoyles, area, dir);
        if (hits > 0) {
            (void)projectile_spend(&game->projectiles, i, &game->debris);
        }
    }
}
