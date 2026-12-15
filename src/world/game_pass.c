/*
 * game_pass.[ch] - Blizzard Pass as a whole (see game_pass.h).
 */
#include "world/game_pass.h"

#include "world/game_archers.h"
#include "world/game_avalanche.h"
#include "world/game_bell.h"
#include "world/game_icicles.h"
#include "world/game_swordsmen.h"
#include "world/game_wanderers.h"
#include "world/game_warps.h"
#include "world/game_wind.h"

void game_update_pass_wind(Game *game)
{
    game_update_wind(game);
}

void game_update_pass(Game *game)
{
    if (!game->pass.present) {
        return;
    }
    game_update_bell(game);
    game_update_wanderers(game);
    game_update_swordsmen(game);
    game_update_archers(game);
    game_update_avalanche(game);
    game_update_icicles(game);
    game_update_warps(game);
}

void game_shove_player_from_pass(Game *game)
{
    if (!game->pass.present) {
        return;
    }
    game_shove_player_from_wanderers(game);
    game_shove_player_from_swordsmen(game);
    game_shove_player_from_archers(game);
    game_shove_player_from_avalanche(game);
    game_shove_player_from_icicles(game);
}
