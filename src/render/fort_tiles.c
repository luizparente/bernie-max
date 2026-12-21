/*
 * fort_tiles.c - How the Snow Fort reads its map (see fort_tiles.h).
 */
#include "render/fort_tiles.h"

#include "presentation/tilestyle.h"
#include "render/draw_tiles.h"

static bool is_open(const TileMap *map, int col, int row)
{
    return !tile_type_is_solid(tilemap_get(map, col, row));
}

static bool is_masonry(TileType type)
{
    return type == TILE_GROUND || type == TILE_CRACKED || type == TILE_GATE || type == TILE_ICE || type == TILE_THIN_ICE;
}

/*
 * Does the ground at (col, row) show its top? Not when more masonry lies over it within four rows (the maze's lid over the dungeon's floor), nor when the maze's roof of ice blocks stands exactly
 * five rows over it (the corridor itself): it is inside. A block, a box or a creature standing on it change nothing.
 */
static bool shows_its_top(const TileMap *map, int col, int row)
{
    for (int up = 1; up <= 4; up++) {
        if (is_masonry(tilemap_get(map, col, row - up))) {
            return false;
        }
    }
    const TileType above = tilemap_get(map, col, row - 1);
    return tilemap_get(map, col, row - 5) != TILE_BRICK && (is_open(map, col, row - 1) || above == TILE_BRICK || above == TILE_PRESENT);
}

SpriteId fort_tile_sprite(const TileMap *map, int col, int row)
{
    const int edges = (is_open(map, col - 1, row) ? TILE_EDGE_LEFT : 0) + (is_open(map, col + 1, row) ? TILE_EDGE_RIGHT : 0);
    switch (tilemap_get(map, col, row)) {
    case TILE_GROUND:
        return (shows_its_top(map, col, row) ? SPRITE_FORT_TOP_0 : SPRITE_FORT_WALL_0) + tile_variant(col, row, FORT_TOP_LOOKS) * 4 + edges;
    case TILE_ICE:
        return SPRITE_FORT_GLAZE_0 + tile_variant(col, row, FORT_TOP_LOOKS) * 4 + edges;
    case TILE_THIN_ICE:
        return SPRITE_FORT_LEDGE_0 + edges;
    case TILE_BRICK:
        return SPRITE_FORT_BLOCK_0 + tile_variant(col, row, FORT_BLOCK_LOOKS) * 2 + (is_open(map, col, row - 1) ? 1 : 0);
    case TILE_PRESENT:
        return SPRITE_TILE_PRESENT_0 + tile_variant(col, row, PRESENT_VARIANTS);
    case TILE_CRACKED:
        return SPRITE_FORT_CRACKED_0 + tile_variant(col, row, FORT_CRACKED_LOOKS);
    case TILE_GATE:
        return SPRITE_FORT_GATE;
    case TILE_SHELF: {
        const int piece = tilemap_get(map, col - 1, row) != TILE_SHELF ? 0 : (tilemap_get(map, col + 1, row) != TILE_SHELF ? 2 : 1);
        return SPRITE_FORT_PLANK_0 + piece;
    }
    case TILE_LADDER:
        return tile_sprite(map, col, row);
    default:
        return SPRITE_COUNT;
    }
}
