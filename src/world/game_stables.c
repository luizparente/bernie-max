/*
 * game_stables.[ch] - Reindeer Stables as a whole (see game_stables.h).
 */
#include "world/game_stables.h"

#include "world/game_brutes.h"
#include "world/game_crows.h"
#include "world/game_scarecrows.h"

void game_update_stables(Game *game)
{
    if (!game->stables.present) {
        return;
    }
    game_update_scarecrows(game);
    game_update_crows(game);
    game_update_brutes(game);
}

void game_shove_player_from_stables(Game *game)
{
    if (!game->stables.present) {
        return;
    }
    game_shove_player_from_scarecrows(game);
    game_shove_player_from_crows(game);
    game_shove_player_from_brutes(game);
}
