/*
 * game_halls.[ch] - See game_halls.h.
 */
#include "world/game_halls.h"

#include "world/game_courtiers.h"
#include "world/game_glass_sentinels.h"
#include "world/game_halls_beams.h"
#include "world/game_halls_chandeliers.h"
#include "world/game_halls_finale.h"
#include "world/game_halls_panels.h"
#include "world/game_halls_rooms.h"
#include "world/game_halls_sockets.h"
#include "world/game_halls_things.h"
#include "world/game_prism_sprites.h"

void game_update_halls(Game *game)
{
    if (!game->halls.present) {
        return;
    }
    game->halls.event_count = 0;
    game_update_halls_chandeliers(game);        /* after the movers have moved: what rides them goes along */
    game_update_halls_panels(game);
    game_update_courtiers(game);
    game_update_prism_sprites(game);
    game_update_glass_sentinels(game);
    game_update_halls_things(game);
    game_update_halls_sockets(game);
    game_update_halls_beams(game);
    game_update_halls_rooms(game);
    game_update_halls_finale(game);
}

void game_shove_player_from_halls(Game *game)
{
    if (!game->halls.present) {
        return;
    }
    game_shove_player_from_courtiers(game);
    game_shove_player_from_prism_sprites(game);
    game_shove_player_from_glass_sentinels(game);
    game_shove_player_from_halls_chandeliers(game);
    game_shove_player_from_halls_beams(game);
    game_shove_player_from_halls_things(game);
}
