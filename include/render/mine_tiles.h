/*
 * mine_tiles.[ch] - How Abandoned Mine reads its map: which sprite each tile takes (the cave's rock, the forest's blocks and ladders, all seen in the dark, and the mine's own scaffold board,
 * crumbling timber and ore chest). Only reads the map; no SDL calls.
 */
#ifndef BERNIE_MINE_TILES_H
#define BERNIE_MINE_TILES_H

#include "render/sprites.h"
#include "world/tilemap.h"

/* The sprite of the tile at (col, row) in the mine, or SPRITE_COUNT when there is nothing to draw. */
SpriteId mine_tile_sprite(const TileMap *map, int col, int row);

#endif /* BERNIE_MINE_TILES_H */
