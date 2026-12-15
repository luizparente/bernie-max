/*
 * game_avalanche.[ch] - The giant snowballs and the world (see game_avalanche.h).
 */
#include "world/game_avalanche.h"

#include "world/game_player.h"

void game_update_avalanche(Game *game)
{
    AvalancheField *field = &game->pass.avalanche;
    const float left = game->camera.x;
    avalanche_update(field, &game->map, left, left + (float)game->view_w, game_player_center_x(game));
    for (int i = 0; i < MAX_SNOWBALLS; i++) {                       /* a ball crashes through whatever stands in its way, thrown the way it rolls */
        const Snowball *ball = &field->items[i];
        if (!ball->active || ball->state != SNOWBALL_ROLLING) {
            continue;
        }
        const Rect box = snowball_rect(ball);
        const int dir = ball->vel.x < 0.0f ? -1 : 1;
        (void)wanderers_strike(&game->pass.wanderers, box, dir);
        (void)swordsmen_strike(&game->pass.swordsmen, box, dir);
        (void)archers_strike(&game->pass.archers, box, dir);
    }
}

void game_shove_player_from_avalanche(Game *game)
{
    const int hit = avalanche_touching(&game->pass.avalanche, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Snowball *ball = &game->pass.avalanche.items[hit];
    (void)player_bump(&game->player, ball->vel.x < 0.0f ? -1 : 1);
}
