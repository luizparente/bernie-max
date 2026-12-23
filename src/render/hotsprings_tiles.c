/*
 * hotsprings_tiles.c - How the Hot Springs reads its map (see hotsprings_tiles.h).
 */
#include "render/hotsprings_tiles.h"

#include "presentation/tilestyle.h"
#include "render/draw_tiles.h"

static bool is_open(const TileMap *map, int col, int row)
{
    return !tile_type_is_solid(tilemap_get(map, col, row));
}

SpriteId hotsprings_tile_sprite(const TileMap *map, int col, int row)
{
    const int edges = (is_open(map, col - 1, row) ? TILE_EDGE_LEFT : 0) + (is_open(map, col + 1, row) ? TILE_EDGE_RIGHT : 0);
    const int look = tile_variant(col, row, HOT_TILE_LOOKS) * 4 + edges;
    switch (tilemap_get(map, col, row)) {
    case TILE_GROUND: {
        const TileType above = tilemap_get(map, col, row - 1);
        if (above == TILE_GROUND || above == TILE_ICE || above == TILE_ROCK) {
            return (SpriteId)(SPRITE_HOT_ROCK_0 + look);
        }
        return (SpriteId)((col * 100 < map->cols * HOT_SNOW_PERCENT ? SPRITE_HOT_SNOW_0 : SPRITE_HOT_MOSS_0) + look);
    }
    case TILE_ROCK:
        return (SpriteId)(SPRITE_HOT_ROCK_0 + look);
    case TILE_ICE:
        return (SpriteId)(SPRITE_HOT_WET_0 + look);
    case TILE_BRICK:
        return (SpriteId)(SPRITE_HOT_BLOCK_0 + tile_variant(col, row, HOT_BLOCK_LOOKS) * 2 + (is_open(map, col, row - 1) ? 1 : 0));
    case TILE_PRESENT:
        return (SpriteId)(SPRITE_TILE_PRESENT_0 + tile_variant(col, row, PRESENT_VARIANTS));
    case TILE_SHELF: {
        const int piece = tilemap_get(map, col - 1, row) != TILE_SHELF ? 0 : (tilemap_get(map, col + 1, row) != TILE_SHELF ? 2 : 1);
        return (SpriteId)((row % 2 != 0 ? SPRITE_HOT_BAMBOO_0 : SPRITE_HOT_DECK_0) + piece);
    }
    case TILE_THIN_ICE:
        return (SpriteId)(SPRITE_HOT_PLANK_0 + edges);
    case TILE_LADDER:
        return (SpriteId)(SPRITE_HOT_LADDER_0 + (tilemap_get(map, col, row - 1) != TILE_LADDER ? 1 : 0));
    default:
        return SPRITE_COUNT;
    }
}
