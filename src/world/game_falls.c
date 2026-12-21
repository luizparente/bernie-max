/*
 * game_falls.[ch] - Arctic Falls as a whole (see game_falls.h).
 */
#include "world/game_falls.h"

#include "world/game_geysers.h"
#include "world/game_icicles.h"
#include "world/game_piranhas.h"
#include "world/game_troopers.h"
#include "world/game_walruses.h"

void game_update_falls(Game *game)
{
    if (!game->falls.present) {
        return;
    }
    game_update_troopers(game);
    game_update_piranhas(game);
    game_update_walruses(game);
    game_update_geysers(game);
    game_update_icicle_field(game, &game->falls.icicles);
}

void game_shove_player_from_falls(Game *game)
{
    if (!game->falls.present) {
        return;
    }
    game_shove_player_from_troopers(game);
    game_shove_player_from_piranhas(game);
    game_shove_player_from_walruses(game);
    game_shove_player_from_geysers(game);
    game_shove_player_from_icicle_field(game, &game->falls.icicles);
}
