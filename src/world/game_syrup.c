/*
 * game_syrup.[ch] - The syrup in the village's pits, and falling into it (see game_syrup.h).
 */
#include "world/game_syrup.h"

#include <math.h>

#include "core/config.h"
#include "world/game_fall.h"
#include "world/game_player.h"

bool syrup_in_column(const TileMap *map, int col)
{
    if (col < 0 || col >= map->cols) {
        return false;
    }
    return !tilemap_is_solid(map, col, map->rows - 1);
}

bool game_in_syrup(const Game *game)
{
    if (game->params.theme != LEVEL_THEME_VILLAGE ||
        game->player.body.pos.y <= SYRUP_SURFACE_Y + SYRUP_SINK_MARGIN_PX) {
        return false;
    }
    return syrup_in_column(&game->map, (int)floorf(game_player_center_x(game) / (float)TILE_SIZE));
}

bool game_fall_into_syrup(Game *game)
{
    if (!game_in_syrup(game)) {
        return false;
    }
    game->syrup_falls++;
    game->syrup_x = game_player_center_x(game);
    game_begin_lava_fall(game, game->syrup_x);      /* the same as the lava and the water: what he held goes back on the nearest bank */
    return true;
}
