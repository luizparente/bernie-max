/*
 * stables_tiles.[ch] - How Reindeer Stables reads its map: the barn's floor is timber and straw from the yard's end to STABLES_HALL_TO_SHARE of the level, and the snow of the forest everywhere else
 * (the yard and the paddock); a bale of hay is a brick; a loft board is a one-way shelf; the ladders and the gift boxes are the forest's own. A tile's picture comes from its place only: never
 * from a block over or beside it (the ground-uniformity rule).
 */
#ifndef BERNIE_STABLES_TILES_H
#define BERNIE_STABLES_TILES_H

#include "render/sprites.h"
#include "world/tilemap.h"

/* True when column `col` of a `cols`-column level is inside the barn (timber floor, the lantern light). */
bool stables_column_is_indoors(int col, int cols);

/* The sprite for the cell, or SPRITE_COUNT for nothing. */
SpriteId stables_tile_sprite(const TileMap *map, int col, int row);

#endif /* BERNIE_STABLES_TILES_H */
