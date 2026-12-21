/*
 * fort_tiles.[ch] - How the Snow Fort reads its map: which sprite each tile takes. Ground with open air (or only a block or a box) over it shows its walkway of snow-brick under a cap of snow, ground under
 * more ground or under a roof the bare masonry inside; ice is the glazed rampart; a brick an ice block (a crenel's cap of snow where nothing stands over it); a present a gift box frozen in; a one-way
 * shelf a plank; a ladder the rope ladder; thin ice a crumbling ledge; the two tiles of the fort's own the cracked wall and the portcullis. A tile's picture comes from its place and never from what
 * stands on it, so a box that is broken leaves the ground as it was. Only reads the map; no SDL calls.
 */
#ifndef BERNIE_FORT_TILES_H
#define BERNIE_FORT_TILES_H

#include "render/sprites.h"
#include "world/tilemap.h"

/* The sprite of the tile at (col, row) in the fort, or SPRITE_COUNT when there is nothing. */
SpriteId fort_tile_sprite(const TileMap *map, int col, int row);

#endif /* BERNIE_FORT_TILES_H */
