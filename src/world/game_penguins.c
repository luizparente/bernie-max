/*
 * game_penguins.[ch] - What the penguins and Bernie do to each other: thrown
 *   out of the screen, struck by snowballs and canes, shoving him away.
 */
#include "world/game_penguins.h"

#include "world/game_player.h"

void game_show_screen_to_penguins(Game *game)
{
    penguins_set_screen(&game->penguins, game->camera.x,
                       game->camera.x + (float)game->view_w);
}

void game_strike_penguins_with_projectiles(Game *game)
{
    for (int i = 0; i < MAX_PENGUINS; i++) {
        const Penguin *penguin = &game->penguins.items[i];
        int dir;
        if (penguin_can_be_struck(penguin) &&
            projectile_strike(&game->projectiles, penguin_rect(penguin),
                              &game->debris, &dir)) {
            penguins_throw(&game->penguins, i, dir);
        }
    }
}

void game_shove_player_from_penguins(Game *game)
{
    const int hit = penguins_touching(&game->penguins, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Penguin *penguin = &game->penguins.items[hit];
    const float away = game_player_center_x(game) -
                       (penguin->body.pos.x + penguin->body.size.x / 2.0f);
    (void)player_bump(&game->player,
                      away < 0.0f ? -1 : (away > 0.0f ? 1 : -(int)penguin->facing));
}
