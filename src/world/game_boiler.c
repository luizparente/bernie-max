/*
 * game_boiler.[ch] - Whether the Elf Workshop's music has gone industrial (see game_boiler.h).
 */
#include "world/game_boiler.h"

#include "core/config.h"
#include "world/game_player.h"

bool game_in_boiler(const Game *game)
{
    return game->params.theme == LEVEL_THEME_WORKSHOP &&
           game_player_center_x(game) >= (float)((game->workshop.layout.boiler_first - WORKSHOP_BOILER_MUSIC_LEAD_COLS) * TILE_SIZE);
}
