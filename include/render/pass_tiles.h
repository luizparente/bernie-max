/*
 * pass_tiles.[ch] - How Blizzard Pass reads its map: which sprite each tile takes (the forest's snow and the lake's rock and ice by moonlight, the pass's own ice wall and branch), and
 * which one-way shelves are rope bridges (a run held at both ends by the ground: draw_rope_bridges.c paints those) and which are branches. Only reads the map; no SDL calls.
 */
#ifndef BERNIE_PASS_TILES_H
#define BERNIE_PASS_TILES_H

#include <stdbool.h>

#include "render/sprites.h"
#include "world/tilemap.h"

/* The sprite of the tile at (col, row) in the pass, or SPRITE_COUNT when something else draws it (a bridge) or there is nothing. */
SpriteId pass_tile_sprite(const TileMap *map, int col, int row);

/* Is the shelf at (col, row) part of a rope bridge? Gives the run's first and last column. */
bool pass_shelf_is_bridge(const TileMap *map, int col, int row, int *first, int *last);

#endif /* BERNIE_PASS_TILES_H */
