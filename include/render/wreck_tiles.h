/*
 * wreck_tiles.[ch] - How the Icebound Wreck reads its map: which sprite each tile takes. A column whose floor is the ship's (its top is a deck's height or more above the bay) shows planks
 * (glazed with ice on the deck, bare in the hold), the bay's ice the lake's glassy ice; bricks are cargo crates, presents treasure chests, a one-way shelf a yardarm (or, over the black
 * water, a floating barrel) and a ladder a frozen rope net. Only reads the map; no SDL calls.
 */
#ifndef BERNIE_WRECK_TILES_H
#define BERNIE_WRECK_TILES_H

#include <stdbool.h>

#include "render/sprites.h"
#include "world/tilemap.h"

/* Is column `col` part of the ship (its floor stands WRECK_DECK_ELEVATION rows above the bay's)? */
bool wreck_column_is_ship(const TileMap *map, int col);

/* The sprite of the tile at (col, row) in the wreck, or SPRITE_COUNT when there is nothing. */
SpriteId wreck_tile_sprite(const TileMap *map, int col, int row);

#endif /* BERNIE_WRECK_TILES_H */
