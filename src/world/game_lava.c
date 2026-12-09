/*
 * game_lava.[ch] - The lava in the cave's pits, and falling into it.
 */
#include "world/game_lava.h"

#include <math.h>

#include "core/config.h"
#include "world/game_fall.h"
#include "world/game_player.h"

bool lava_in_column(const TileMap *map, int col)
{
    if (col < 0 || col >= map->cols) {
        return false;
    }
    /* A lake wherever the floor is missing: stones standing in it (the wide fields) float on the lava. */
    return !tilemap_is_solid(map, col, map->rows - 1);
}

bool game_in_lava(const Game *game)
{
    if (game->params.theme != LEVEL_THEME_CAVE ||
        game->player.body.pos.y <= LAVA_SURFACE_Y + LAVA_SINK_MARGIN_PX) {
        return false;
    }
    return lava_in_column(&game->map, (int)floorf(game_player_center_x(game) / (float)TILE_SIZE));
}

bool game_fall_into_lava(Game *game)
{
    if (!game_in_lava(game)) {
        return false;
    }
    game->lava_falls++;
    game->lava_x = game_player_center_x(game);
    game_begin_lava_fall(game, game->lava_x);
    return true;
}
