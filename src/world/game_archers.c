/*
 * game_archers.[ch] - Bone Archers and the world: they draw and loose arrows (the wind bends them), and are thrown by every blow.
 */
#include "player/player_shield.h"
#include "world/game_archers.h"

#include "world/game_blows.h"
#include "world/game_player.h"

static int strike_archers(void *field, Rect box, int dir)
{
    return archers_strike(field, box, dir);
}

void game_update_archers(Game *game)
{
    ArcherField *field = &game->pass.archers;
    const Body *body = &game->player.body;
    const Vec2 feet = game_player_down(game) ? game->respawn_feet : (Vec2){ game_player_center_x(game), body->pos.y + body->size.y };
    const int hits = archers_update(field, &game->map, feet, body_rect(body), &game->pass.wind);
    for (int i = 0; i < hits && !game_player_down(game); i++) {
        (void)player_bump_projectile(&game->player, game->pass.wind.time >= 0.0f ? -(int)game->player.facing : 1);
    }
    if (game->pass.wind.calm_left > 0.0f) {                                    /* the staff's bubble: no arrow gets through it */
        (void)archers_block_arrows(field, game->pass.wind.calm_x, game->pass.wind.calm_y, game->pass.wind.calm_radius);
    }
    game_apply_blows(game, strike_archers, field);
}

void game_shove_player_from_archers(Game *game)
{
    const int hit = archers_touching(&game->pass.archers, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Rect box = archer_rect(&game->pass.archers.items[hit]);
    const float away = game_player_center_x(game) - (box.x + box.w / 2.0f);
    (void)player_bump(&game->player, away < 0.0f ? -1 : 1);
}
