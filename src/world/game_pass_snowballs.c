/*
 * game_pass_snowballs.[ch] - Snowballs and thrown canes against Blizzard Pass's creatures (see game_pass_snowballs.h).
 */
#include "world/game_pass_snowballs.h"

void game_strike_pass_with_projectiles(Game *game)
{
    if (!game->pass.present) {
        return;
    }
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *projectile = &game->projectiles.items[i];
        if (projectile->state != PROJECTILE_FLYING) {
            continue;
        }
        const Rect area = body_rect(&projectile->body);
        const int dir = projectile->body.vel.x < 0.0f ? -1 : 1;
        const int hits = wanderers_strike(&game->pass.wanderers, area, dir) +
                         swordsmen_strike(&game->pass.swordsmen, area, dir) +
                         archers_strike(&game->pass.archers, area, dir);
        if (hits > 0) {
            (void)projectile_spend(&game->projectiles, i, &game->debris);
        }
    }
}
