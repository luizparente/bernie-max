/*
 * game_bell_chamber.[ch] - The Bell Chamber (see game_bell_chamber.h).
 */
#include "world/game_bell_chamber.h"

#include <stddef.h>

#include "core/config.h"
#include "world/game_player.h"

bool game_in_bell_chamber(const Game *game)
{
    return game != NULL && game->clocktower.present && game->clocktower.layout.bell_first > 0 &&
           game_player_center_x(game) >= (float)(game->clocktower.layout.bell_first * TILE_SIZE);
}
