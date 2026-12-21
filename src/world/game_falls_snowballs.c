/*
 * game_falls_snowballs.[ch] - Snowballs and thrown canes against Arctic Falls' creatures (see game_falls_snowballs.h).
 */
#include "world/game_falls_snowballs.h"

void game_strike_falls_with_projectiles(Game *game)
{
    if (!game->falls.present) {
        return;
    }
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *projectile = &game->projectiles.items[i];
        if (projectile->state != PROJECTILE_FLYING) {
            continue;
        }
        const Rect area = body_rect(&projectile->body);
        const int dir = projectile->body.vel.x < 0.0f ? -1 : 1;
        const int hits = troopers_strike(&game->falls.troopers, area, dir) +
                         piranhas_strike(&game->falls.piranhas, area, dir) +
                         walruses_strike(&game->falls.walruses, area, dir);
        if (hits > 0) {
            (void)projectile_spend(&game->projectiles, i, &game->debris);
        }
    }
}
