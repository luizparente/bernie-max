/*
 * game_tinsel.[ch] - The tangled tinsel and the world (see game_tinsel.h).
 */
#include "world/game_tinsel.h"

#include "core/mathutil.h"
#include "world/game_player.h"

void game_update_tinsel(Game *game)
{
    if (tinsels_update(&game->workshop.tinsels, body_rect(&game->player.body))) {
        game->player.sticky_timer = maxf(game->player.sticky_timer, TINSEL_TANGLE_TIME);
    }
}
