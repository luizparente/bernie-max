/*
 * game_wanderers.[ch] - Bone Wanderers and the world: they walk, rise from their heaps, and are thrown by every blow.
 */
#include "world/game_wanderers.h"

#include "world/game_blows.h"
#include "world/game_player.h"

static int strike_wanderers(void *field, Rect box, int dir)
{
    return wanderers_strike(field, box, dir);
}

void game_update_wanderers(Game *game)
{
    WandererField *field = &game->pass.wanderers;
    const Body *body = &game->player.body;
    const Vec2 feet = game_player_down(game) ? game->respawn_feet : (Vec2){ game_player_center_x(game), body->pos.y + body->size.y };
    wanderers_update(field, &game->map, feet, &game->pass.wind);
    game_apply_blows(game, strike_wanderers, field);
}

void game_shove_player_from_wanderers(Game *game)
{
    const int hit = wanderers_touching(&game->pass.wanderers, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Rect box = wanderer_rect(&game->pass.wanderers.items[hit]);
    const float away = game_player_center_x(game) - (box.x + box.w / 2.0f);
    (void)player_bump(&game->player, away < 0.0f ? -1 : 1);
}
