/*
 * mine_tiles.c - How Abandoned Mine reads its map (see mine_tiles.h).
 */
#include "render/mine_tiles.h"

#include "presentation/tilestyle.h"
#include "render/draw_tiles.h"


/* The ladder through the gallery's raised floor has a one-way plank in its column that keeps the floor whole: it is a rung of one ladder, not a break in it (the user, 2026-12-18: "a gap... one continuous ladder"). */
static bool ladder_plank(const TileMap *map, int col, int row)
{
    return tilemap_get(map, col, row - 1) == TILE_LADDER && tilemap_get(map, col, row + 1) == TILE_LADDER;
}

/* Does the ladder go on above this rung (straight, or through such a plank)? */
static bool ladder_above(const TileMap *map, int col, int row)
{
    return tilemap_get(map, col, row - 1) == TILE_LADDER || (tilemap_get(map, col, row - 1) == TILE_SHELF && ladder_plank(map, col, row - 1));
}

/* Open air, or a chest: what stands on the ground is not part of it, so the ground reads the same before and after he breaks it (the user, 2026-12-19: "uniformity is key"). */
static bool is_open(const TileMap *map, int col, int row)
{
    return !tile_type_is_solid(tilemap_get(map, col, row)) || tilemap_get(map, col, row) == TILE_PRESENT;
}

SpriteId mine_tile_sprite(const TileMap *map, int col, int row)
{
    const int edges = (is_open(map, col - 1, row) ? TILE_EDGE_LEFT : 0) + (is_open(map, col + 1, row) ? TILE_EDGE_RIGHT : 0);
    switch (tilemap_get(map, col, row)) {
    case TILE_GROUND:
        return (is_open(map, col, row - 1) ? SPRITE_CAVE_TOP_0 : SPRITE_CAVE_ROCK_0) + tile_variant(col, row, GROUND_VARIANTS) * 4 + edges;
    case TILE_ROCK:
        return row == CAVE_ROOF_ROWS - 1 ? SPRITE_CAVE_CEILING_0 + tile_variant(col, row, CAVE_CEILING_LOOKS)
                                         : SPRITE_CAVE_ROCK_0 + tile_variant(col, row, GROUND_VARIANTS) * 4;
    case TILE_BRICK:
        return SPRITE_TILE_BRICK_0 + tile_variant(col, row, BRICK_VARIANTS);       /* a stone block: no snow, no icicles (the cave's rule) */
    case TILE_PRESENT:
        return SPRITE_MINE_CHEST_0 + tile_variant(col, row, MINE_CHEST_LOOKS);
    case TILE_THIN_ICE:
        return SPRITE_MINE_TIMBER_0 + tile_variant(col, row, MINE_TIMBER_LOOKS);
    case TILE_SHELF:
        if (ladder_plank(map, col, row)) {                                         /* the plank that keeps the floor whole is a rung of the ladder through it */
            return SPRITE_TILE_LADDER_0 + tile_variant(col, row, LADDER_VARIANTS);
        }
        return SPRITE_MINE_PLANK_0 + (tilemap_get(map, col - 1, row) != TILE_SHELF ? 0 : (tilemap_get(map, col + 1, row) != TILE_SHELF ? 2 : 1));
    case TILE_LADDER:
        return !ladder_above(map, col, row) ? SPRITE_TILE_LADDER_TOP : SPRITE_TILE_LADDER_0 + tile_variant(col, row, LADDER_VARIANTS);
    default:
        return SPRITE_COUNT;
    }
}
