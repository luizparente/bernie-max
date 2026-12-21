/*
 * game_cannoneers.[ch] - The Frozen Cannoneers and the world (see game_cannoneers.h).
 */
#include "player/player_shield.h"
#include "world/game_cannoneers.h"

#include "world/game_blows.h"
#include "world/game_fling.h"
#include "world/game_player.h"
#include "world/game_stage_clear.h"

static int strike_cannoneers(void *field, Rect box, int dir)
{
    return cannoneers_strike(field, box, dir);
}

void game_update_cannoneers(Game *game)
{
    CannoneerField *field = &game->wreck.cannoneers;
    const Body *body = &game->player.body;
    const Vec2 middle = game_player_down(game) ? (Vec2){ game->respawn_feet.x, game->respawn_feet.y - body->size.y / 2.0f }
                                               : (Vec2){ game_player_center_x(game), body->pos.y + body->size.y / 2.0f };
    field->screen = game_fling_screen(game);
    const int hits = cannoneers_update(field, &game->map, middle, body_rect(body), &game->wreck.listing);
    if (hits > 0 && !game_player_down(game) && !game_stage_cleared(game)) {
        for (int i = 0; i < MAX_CANNONBALLS; i++) {                     /* the ball that hit him throws him the way it was going */
            if ((field->balls[i].events & CANNONBALL_EVENT_HIT) != 0u) {
                (void)player_bump_projectile(&game->player, field->balls[i].vel.x < 0.0f ? -1 : 1);
            }
        }
    }
    game_apply_blows(game, strike_cannoneers, field);
}

void game_shove_player_from_cannoneers(Game *game)
{
    const CannoneerField *field = &game->wreck.cannoneers;
    const int hit = cannoneers_touching(field, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Rect box = cannoneer_rect(&field->items[hit]);
    const float away = game_player_center_x(game) - (box.x + box.w / 2.0f);
    (void)player_bump(&game->player, away < 0.0f ? -1 : 1);
}
