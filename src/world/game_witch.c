/*
 * game_witch.[ch] - The witch at the very end of Aurora Ridge (see game_witch.h).
 */
#include "world/game_witch.h"

void game_update_witch(Game *game)
{
    if (game->has_goal && game->camera.x + (float)game->view_w >= game_goal_x(game) - WITCH_LEAD_PX) {
        witch_start(&game->witch);
    }
    witch_update(&game->witch, (float)game->view_w);
}
