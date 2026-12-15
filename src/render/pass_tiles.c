/*
 * pass_tiles.[ch] - How Blizzard Pass reads its map (see pass_tiles.h).
 */
#include "render/pass_tiles.h"

#include "presentation/tilestyle.h"
#include "render/draw_tiles.h"

/* A run of shelf longer than this is a walkway of planks, not a branch (the graveyard's route). */
#define BRANCH_MAX_COLS 5

static bool is_open(const TileMap *map, int col, int row)
{
    return !tile_type_is_solid(tilemap_get(map, col, row));
}

bool pass_shelf_is_bridge(const TileMap *map, int col, int row, int *first, int *last)
{
    int a = col;
    int b = col;
    while (tilemap_get(map, a - 1, row) == TILE_SHELF) {
        a--;
    }
    while (tilemap_get(map, b + 1, row) == TILE_SHELF) {
        b++;
    }
    const bool held = tile_type_is_solid(tilemap_get(map, a - 1, row)) && tile_type_is_solid(tilemap_get(map, b + 1, row));
    *first = a;
    *last = b;
    return held || b - a + 1 > BRANCH_MAX_COLS;
}

SpriteId pass_tile_sprite(const TileMap *map, int col, int row)
{
    const int edges = (is_open(map, col - 1, row) ? TILE_EDGE_LEFT : 0) + (is_open(map, col + 1, row) ? TILE_EDGE_RIGHT : 0);
    switch (tilemap_get(map, col, row)) {
    case TILE_ICE:
    case TILE_THIN_ICE:
        return SPRITE_LAKE_ICE_0 + tile_variant(col, row, LAKE_ICE_LOOKS) * 4 + edges;
    case TILE_BRICK:
        return (is_open(map, col, row - 1) ? SPRITE_LAKE_ROCK_TOP_0 : SPRITE_LAKE_ROCK_0) + tile_variant(col, row, LAKE_ROCK_LOOKS);
    case TILE_ROCK:
        return SPRITE_COUNT;                                    /* a wrecked sled stands there: draw_sleds.c */
    case TILE_LADDER:
        return SPRITE_PASS_ICEWALL_0 + (tilemap_get(map, col, row - 1) != TILE_LADDER ? 2 : row % 2);
    case TILE_SHELF: {
        int first;
        int last;
        if (pass_shelf_is_bridge(map, col, row, &first, &last)) {
            return SPRITE_COUNT;
        }
        return SPRITE_PASS_BRANCH_0 + (col == first ? 0 : (col == last ? 2 : 1));
    }
    default:
        return tile_sprite(map, col, row);
    }
}
