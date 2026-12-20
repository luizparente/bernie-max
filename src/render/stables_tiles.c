/*
 * stables_tiles.[ch] - How Reindeer Stables reads its map (see stables_tiles.h).
 */
#include "render/stables_tiles.h"

#include "core/config.h"
#include "core/tuning.h"
#include "presentation/tilestyle.h"
#include "render/draw_tiles.h"

static bool is_open(const TileMap *map, int col, int row)
{
    return !tile_type_is_solid(tilemap_get(map, col, row));
}

/* The deck plank that keeps the loft whole where a ladder goes through it is a rung of that ladder, not a break in it (the user, 2026-12-20: "ladders are broken with a hole in the middle"; the mine's rule). */
static bool ladder_plank(const TileMap *map, int col, int row)
{
    return tilemap_get(map, col, row - 1) == TILE_LADDER && tilemap_get(map, col, row + 1) == TILE_LADDER;
}

static bool ladder_above(const TileMap *map, int col, int row)
{
    return tilemap_get(map, col, row - 1) == TILE_LADDER || (tilemap_get(map, col, row - 1) == TILE_SHELF && ladder_plank(map, col, row - 1));
}

bool stables_column_is_indoors(int col, int cols)
{
    const float share = (float)col / (float)cols;
    return share >= STABLES_YARD_TO_SHARE && share < STABLES_HALL_TO_SHARE;
}

SpriteId stables_tile_sprite(const TileMap *map, int col, int row)
{
    const int edges = (is_open(map, col - 1, row) ? TILE_EDGE_LEFT : 0) + (is_open(map, col + 1, row) ? TILE_EDGE_RIGHT : 0);
    const bool indoors = stables_column_is_indoors(col, map->cols);
    switch (tilemap_get(map, col, row)) {
    case TILE_GROUND:
        if (!indoors) {
            return tile_sprite(map, col, row);                      /* the yard and the paddock are snow, as the forest's */
        }
        return (tilemap_is_snowy(map, col, row) ? SPRITE_STABLES_FLOOR_0 : SPRITE_STABLES_DEEP_0) + tile_variant(col, row, STABLES_FLOOR_LOOKS) * 4 + edges;
    case TILE_BRICK:
        return SPRITE_STABLES_BALE_0 + tile_variant(col, row, STABLES_BALE_LOOKS) * 2 + (is_open(map, col, row - 1) ? 1 : 0);
    case TILE_SHELF: {
        if (ladder_plank(map, col, row)) {
            return SPRITE_TILE_LADDER_0 + tile_variant(col, row, LADDER_VARIANTS);
        }
        const int piece = tilemap_get(map, col - 1, row) != TILE_SHELF ? 0 : (tilemap_get(map, col + 1, row) != TILE_SHELF ? 2 : 1);
        return SPRITE_STABLES_BOARD_0 + piece;
    }
    case TILE_THIN_ICE:
        return SPRITE_MINE_TIMBER_0 + tile_variant(col, row, MINE_TIMBER_LOOKS);            /* a rotted board: the mine's crumbling timber (the user, 2026-12-20); it falls 0.6 s after the first step */
    case TILE_LADDER:
        return !ladder_above(map, col, row) ? SPRITE_TILE_LADDER_TOP : SPRITE_TILE_LADDER_0 + tile_variant(col, row, LADDER_VARIANTS);
    default:
        return tile_sprite(map, col, row);                          /* the gift boxes and the ladders are the forest's */
    }
}
