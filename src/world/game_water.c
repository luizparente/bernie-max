/*
 * game_water.[ch] - The water under the lake's ice, and falling into it (see game_water.h).
 */
#include "world/game_water.h"

#include <math.h>

#include "core/config.h"
#include "world/game_fall.h"
#include "world/game_player.h"

bool water_in_column(const TileMap *map, int col)
{
    if (col < 0 || col >= map->cols) {
        return false;
    }
    return !tilemap_is_solid(map, col, map->rows - 1);
}

bool game_in_water(const Game *game)
{
    if ((game->params.theme != LEVEL_THEME_LAKE && game->params.theme != LEVEL_THEME_WRECK && game->params.theme != LEVEL_THEME_FORT && game->params.theme != LEVEL_THEME_FALLS && game->params.theme != LEVEL_THEME_HOTSPRINGS) ||
        game->player.body.pos.y <= WATER_SURFACE_Y + WATER_SINK_MARGIN_PX) {
        return false;
    }
    return water_in_column(&game->map, (int)floorf(game_player_center_x(game) / (float)TILE_SIZE));
}

bool game_fall_into_water(Game *game)
{
    if (!game_in_water(game)) {
        return false;
    }
    game->water_falls++;
    game->water_x = game_player_center_x(game);
    game_begin_lava_fall(game, game->water_x);      /* the same as the lava: what he held goes back on the nearest bank */
    return true;
}
