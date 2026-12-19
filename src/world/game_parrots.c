/*
 * game_parrots.[ch] - The Spectral Parrots and the world (see game_parrots.h).
 */
#include "world/game_parrots.h"

#include "world/game_blows.h"
#include "world/game_fling.h"
#include "world/game_player.h"

static int strike_parrots(void *field, Rect box, int dir)
{
    return parrots_strike(field, box, dir);
}

void game_update_parrots(Game *game)
{
    ParrotField *field = &game->wreck.parrots;
    const Body *body = &game->player.body;
    const Vec2 middle = game_player_down(game) ? (Vec2){ game->respawn_feet.x, game->respawn_feet.y - body->size.y / 2.0f }
                                               : (Vec2){ game_player_center_x(game), body->pos.y + body->size.y / 2.0f };
    field->screen = game_fling_screen(game);
    parrots_update(field, middle);
    game_apply_blows(game, strike_parrots, field);
}

void game_shove_player_from_parrots(Game *game)
{
    const ParrotField *field = &game->wreck.parrots;
    const int hit = parrots_touching(field, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Rect box = parrot_rect(&field->items[hit]);
    const float away = game_player_center_x(game) - (box.x + box.w / 2.0f);
    (void)player_bump(&game->player, away < 0.0f ? -1 : 1);
}
