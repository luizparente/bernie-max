/*
 * game_swordsmen.[ch] - Bone Swordsmen and the world: they advance, raise the sword and lunge, and are thrown by every blow.
 */
#include "world/game_swordsmen.h"

#include "world/game_blows.h"
#include "world/game_player.h"

static int strike_swordsmen(void *field, Rect box, int dir)
{
    return swordsmen_strike(field, box, dir);
}

void game_update_swordsmen(Game *game)
{
    SwordsmanField *field = &game->pass.swordsmen;
    const Body *body = &game->player.body;
    const Vec2 feet = game_player_down(game) ? game->respawn_feet : (Vec2){ game_player_center_x(game), body->pos.y + body->size.y };
    swordsmen_update(field, &game->map, feet, &game->pass.wind);
    game_apply_blows(game, strike_swordsmen, field);
}

void game_shove_player_from_swordsmen(Game *game)
{
    const int hit = swordsmen_touching(&game->pass.swordsmen, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Rect box = swordsman_rect(&game->pass.swordsmen.items[hit]);
    const float away = game_player_center_x(game) - (box.x + box.w / 2.0f);
    (void)player_bump(&game->player, away < 0.0f ? -1 : 1);
}
