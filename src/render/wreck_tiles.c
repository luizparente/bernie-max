/*
 * wreck_tiles.[ch] - How the Icebound Wreck reads its map (see wreck_tiles.h).
 */
#include "render/wreck_tiles.h"

#include "core/config.h"
#include "presentation/tilestyle.h"
#include "render/draw_tiles.h"
#include "world/level_builder.h"

static bool is_open(const TileMap *map, int col, int row)
{
    return !tile_type_is_solid(tilemap_get(map, col, row));
}

bool wreck_column_is_ship(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        const TileType type = tilemap_get(map, col, row);
        if (type == TILE_ICE || type == TILE_THIN_ICE || type == TILE_GROUND) {            /* the FLOOR decides, not a crate, a chest or a spar over it (a stack of crates, or a block up on a yardarm, once turned the bay's ice into a dark deck and hull) */
            return row <= BASE_SURFACE_ROW - WRECK_DECK_ELEVATION;
        }
    }
    return false;
}

/* A one-way plank over black water is a floating barrel; any other is a yardarm. */
static bool shelf_floats(const TileMap *map, int col)
{
    return is_open(map, col, map->rows - 1);
}

/* The bay's surface row, ground that open air lies over: is it the plate a deck's hatch opens onto (a run of such ground with a ship's column at each end), rather than the bay's ice? */
static bool is_hatch_plate(const TileMap *map, int col)
{
    int left = col;
    int right = col;
    while (left >= 0 && tilemap_get(map, left, BASE_SURFACE_ROW) == TILE_GROUND && !tile_type_is_solid(tilemap_get(map, left, BASE_SURFACE_ROW - 1))) {
        left--;
    }
    while (right < map->cols && tilemap_get(map, right, BASE_SURFACE_ROW) == TILE_GROUND && !tile_type_is_solid(tilemap_get(map, right, BASE_SURFACE_ROW - 1))) {
        right++;
    }
    return left >= 0 && right < map->cols && wreck_column_is_ship(map, left) && wreck_column_is_ship(map, right);
}

/*
 * Ground that is the surface shows its top, the deck's snowy planks or the bay's ice, never the hull or the deep ice under it. Which ground is the surface depends on its ROW and never on what stands
 * on it (the user, 2026-12-19, twice: "uniformity is key", after he broke the crates that stood on bay ground, and under crates that hang a tile up): on the deck's own level, and on the bay's
 * (BASE_SURFACE_ROW) whether a crate, a chest or only air is over it, so a crate that is broken leaves the ice exactly as it was. The one ground in those rows that is not a top is the plate a hatch
 * opens onto (ground on the bay's row between two ship columns): that stays deep. Ground under ground is the hull or the deep ice.
 */
static bool shows_its_top(const TileMap *map, int col, int row)
{
    const TileType above = tilemap_get(map, col, row - 1);
    const bool free_above = !tile_type_is_solid(above) || above == TILE_BRICK || above == TILE_PRESENT;       /* (a crate or a chest, or air: the same, so breaking one changes nothing) */
    const bool surface_row = row <= BASE_SURFACE_ROW - WRECK_DECK_ELEVATION || (row == BASE_SURFACE_ROW && !wreck_column_is_ship(map, col) && !is_hatch_plate(map, col));
    return free_above && surface_row;
}

SpriteId wreck_tile_sprite(const TileMap *map, int col, int row)
{
    const int edges = (is_open(map, col - 1, row) ? TILE_EDGE_LEFT : 0) + (is_open(map, col + 1, row) ? TILE_EDGE_RIGHT : 0);
    switch (tilemap_get(map, col, row)) {
    case TILE_ICE:
        return wreck_column_is_ship(map, col) ? SPRITE_WRECK_DECK_0 + tile_variant(col, row, WRECK_DECK_LOOKS) * 4 + edges
                                              : SPRITE_LAKE_ICE_0 + tile_variant(col, row, LAKE_ICE_LOOKS) * 4 + edges;
    case TILE_THIN_ICE:                                 /* the bay's cracked plates are the same ice (draw_thin_cracks.c shows they are thin) */
        return SPRITE_LAKE_ICE_0 + tile_variant(col, row, LAKE_ICE_LOOKS) * 4 + edges;
    case TILE_GROUND:
        if (shows_its_top(map, col, row)) {
            return row <= BASE_SURFACE_ROW - WRECK_DECK_ELEVATION ? SPRITE_WRECK_DECK_0 + tile_variant(col, row, WRECK_DECK_LOOKS) * 4 + edges   /* (its own row says which: a stack of crates must not make a bay column a ship) */
                                                                  : SPRITE_LAKE_ICE_0 + tile_variant(col, row, LAKE_ICE_LOOKS) * 4 + edges;
        }
        return wreck_column_is_ship(map, col) ? SPRITE_WRECK_HULL_0 + tile_variant(col, row, WRECK_HULL_LOOKS) * 4 + edges
                                              : SPRITE_LAKE_DEEP_0 + tile_variant(col, row, LAKE_ICE_LOOKS) * 4 + edges;
    case TILE_BRICK:
        return SPRITE_WRECK_CRATE_0 + tile_variant(col, row, WRECK_CRATE_LOOKS) * 2 + (is_open(map, col, row - 1) ? 1 : 0);
    case TILE_PRESENT:
        return SPRITE_WRECK_CHEST_0 + tile_variant(col, row, WRECK_CHEST_LOOKS);
    case TILE_SHELF: {
        const int piece = tilemap_get(map, col - 1, row) != TILE_SHELF ? 0 : (tilemap_get(map, col + 1, row) != TILE_SHELF ? 2 : 1);
        return (shelf_floats(map, col) ? SPRITE_WRECK_BARREL_0 : SPRITE_WRECK_YARD_0) + piece;
    }
    case TILE_LADDER:
        return SPRITE_WRECK_NET_0 + (tilemap_get(map, col, row - 1) != TILE_LADDER ? 2 : row % 2);
    default:
        return SPRITE_COUNT;
    }
}
