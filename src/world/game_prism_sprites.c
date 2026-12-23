/*
 * game_prism_sprites.[ch] - See game_prism_sprites.h.
 */
#include "world/game_prism_sprites.h"

#include "world/game_blows.h"
#include "world/game_fling.h"

static int strike(void *field, Rect box, int dir)
{
    return prism_sprites_strike(field, box, dir);
}

void game_update_prism_sprites(Game *game)
{
    PrismSpriteField *field = &game->halls.prisms;
    field->screen = game_fling_screen(game);
    prism_sprites_update(field, body_rect(&game->player.body));
    game_apply_blows(game, strike, field);
}

void game_shove_player_from_prism_sprites(Game *game)
{
    int push = 1;
    if (prism_sprites_touching(&game->halls.prisms, &game->map, body_rect(&game->player.body), &push) >= 0) {
        (void)player_bump(&game->player, push);
    }
}
