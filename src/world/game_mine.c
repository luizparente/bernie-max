/*
 * game_mine.c - Abandoned Mine as a whole, one tick (see game_mine.h).
 */
#include "world/game_mine.h"

#include "core/config.h"
#include "core/mathutil.h"
#include "world/mine_light.h"

void game_update_mine(Game *game)
{
    Mine *mine = &game->mine;
    if (!mine->present) {
        return;
    }
    if (game->player.has_lantern && game->player.lantern_is_torch) {
        mine->torch_found = true;                           /* the moment he holds it, his light grows (and stays so: it is the stage's) */
    }
    const float target = mine_light_target(game);
    mine->light_radius = approachf(mine->light_radius, target, MINE_LIGHT_GROW_PX_PER_S * TICK_DT);
}
