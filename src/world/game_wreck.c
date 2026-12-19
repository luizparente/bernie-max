/*
 * game_wreck.[ch] - The Icebound Wreck as a whole (see game_wreck.h).
 */
#include "world/game_wreck.h"

#include "world/game_barrels.h"
#include "world/game_cannoneers.h"
#include "world/game_icicles.h"
#include "world/game_parrots.h"
#include "world/game_player.h"
#include "world/game_scuttlers.h"
#include "world/game_warps.h"

void game_update_wreck(Game *game)
{
    if (!game->wreck.present) {
        return;
    }
    wreck_props_update(&game->wreck.props, game_player_center_x(game), game_player_center_y(game));
    game_update_barrels(game);
    game_update_scuttlers(game);
    game_update_parrots(game);
    game_update_cannoneers(game);
    game_update_icicle_field(game, &game->wreck.icicles);
    game_update_warps(game);
}

void game_shove_player_from_wreck(Game *game)
{
    if (!game->wreck.present) {
        return;
    }
    game_shove_player_from_barrels(game);
    game_shove_player_from_scuttlers(game);
    game_shove_player_from_parrots(game);
    game_shove_player_from_cannoneers(game);
    game_shove_player_from_icicle_field(game, &game->wreck.icicles);
}
