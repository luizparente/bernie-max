/*
 * game_halls_snowballs.[ch] - See game_halls_snowballs.h.
 */
#include "world/game_halls_snowballs.h"

#include "world/game_halls_things.h"

void game_strike_halls_with_projectiles(Game *game)
{
    if (!game->halls.present) {
        return;
    }
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *projectile = &game->projectiles.items[i];
        if (projectile->state != PROJECTILE_FLYING) {
            continue;
        }
        const Rect area = body_rect(&projectile->body);
        const int dir = projectile->body.vel.x < 0.0f ? -1 : 1;
        const int hits = courtiers_strike(&game->halls.courtiers, area, dir) +
                         prism_sprites_strike(&game->halls.prisms, area, dir) +
                         glass_sentinels_strike(&game->halls.sentinels, area, dir) +
                         game_halls_shatter(game, area);
        if (hits > 0) {
            (void)projectile_spend(&game->projectiles, i, &game->debris);
        }
    }
}
