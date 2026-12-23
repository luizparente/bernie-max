/*
 * hotsprings_tiles.[ch] - How the Hot Springs reads its map: which of its tiles a cell is, from its place only (never from a breakable block or a creature standing on it). Open-topped
 * ground is capped with snow on the trail (the first HOT_SNOW_PERCENT of the level) and with a warm moss lip past it; wet rock is TILE_ICE; a one-way shelf is the bathhouse deck, or a
 * bamboo ledge on odd rows; the rotten plank is TILE_THIN_ICE; a ladder is a rope ladder.
 */
#ifndef BERNIE_HOTSPRINGS_TILES_H
#define BERNIE_HOTSPRINGS_TILES_H

#include "render/sprites.h"
#include "world/tilemap.h"

#define HOT_SNOW_PERCENT 24

SpriteId hotsprings_tile_sprite(const TileMap *map, int col, int row);

#endif /* BERNIE_HOTSPRINGS_TILES_H */
