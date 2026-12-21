/*
 * game_rapids.[ch] - The Rapids Crossing (see game_rapids.h).
 */
#include "world/game_rapids.h"

#include <stddef.h>

#include "core/config.h"
#include "world/game_player.h"

bool game_in_rapids(const Game *game)
{
    return game != NULL && game->falls.present && game->falls.layout.rapids_first > 0 && game_player_center_x(game) >= (float)(game->falls.layout.rapids_first * TILE_SIZE);
}
