/*
 * game_piranhas.[ch] - The Icefang Piranhas and the world (see game_piranhas.h).
 */
#include "world/game_piranhas.h"

#include "world/game_blows.h"
#include "world/game_fling.h"
#include "world/game_player.h"

static int strike_piranhas(void *field, Rect box, int dir)
{
    return piranhas_strike(field, box, dir);
}

void game_update_piranhas(Game *game)
{
    PiranhaField *field = &game->falls.piranhas;
    field->screen = game_fling_screen(game);
    piranhas_update(field, body_rect(&game->player.body));
    game_apply_blows(game, strike_piranhas, field);
}

void game_shove_player_from_piranhas(Game *game)
{
    const PiranhaField *field = &game->falls.piranhas;
    const int hit = piranhas_touching(field, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Rect box = piranha_rect(&field->items[hit]);
    const float away = game_player_center_x(game) - (box.x + box.w / 2.0f);
    (void)player_bump(&game->player, away < 0.0f ? -1 : 1);
}
