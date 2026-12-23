/*
 * tilemap.h - Grid of tiles that forms the static world.
 *
 * World bounds: the left and right edges behave as solid walls, while the
 * space above and below the map is open (so pits and tall jumps work).
 */
#ifndef BERNIE_TILEMAP_H
#define BERNIE_TILEMAP_H

#include <stdbool.h>

#include "core/geometry.h"

typedef enum TileType {
    TILE_EMPTY = 0,
    TILE_GROUND,    /* solid terrain */
    TILE_BRICK,     /* solid, cannot be destroyed */
    TILE_PRESENT,   /* solid, destroyed by Bernie's punch */
    TILE_LADDER,    /* not solid: Bernie climbs it (see player.h) */
    TILE_SHELF,     /* one-way: not solid, but a body falling onto it from above lands on it (see physics.h) */
    TILE_ROCK,      /* solid, cannot be destroyed, never has snow: the roof of the cave (level_cave.h) */
    TILE_ICE,       /* solid and slippery: the lake's floor (level_lake.h); never has snow on it */
    TILE_THIN_ICE,  /* ice that breaks 5 s after the first step on it (world/thin_ice.h): solid until then, then a hole */
    TILE_BELT,      /* solid floor that carries whatever stands on it along (world/belt.h): the Elf Workshop's conveyor belts */
    TILE_FROST_WALL,/* solid, a thin cracked wall of ice with a glimmer behind it (Arctic Falls): no fist breaks it, only the Narwhal Harpoon's charged throw (items/harpoon.h) */
    TILE_HARPOON_STEP,/* one-way, the step a stuck Narwhal Harpoon makes for HARPOON_STEP_TIME seconds (items/harpoon_steps.h): drawn by draw_harpoon_steps.c, never by the tile painters */
    TILE_CRACKED,   /* solid, cannot be punched: a cracked snow-brick wall of the Snow Fort that only the Holly Shield's dash breaks (world/game_cracked.h) */
    TILE_GATE,      /* solid, cannot be punched: the Snow Fort's closed portcullis (world/portcullis.h turns its cells to this and back to nothing) */
    TILE_TYPE_COUNT
} TileType;

/* One cell of the map and what it held. */
typedef struct TileCell {
    int col;
    int row;
    TileType type;
} TileCell;

typedef struct TileMap {
    int cols;
    int rows;
    TileType *tiles;    /* row-major, owned by the map */
} TileMap;

/* Allocates an all-empty map. Returns false on invalid size or no memory. */
bool tilemap_init(TileMap *map, int cols, int rows);
void tilemap_free(TileMap *map);

/*
 * Builds a map from ASCII rows (all of equal length):
 *   '.' empty   '#' ground   'B' brick   'X' present   'H' ladder   '=' shelf (one-way)
 *   'P' player spawn
 * When `spawn` is non-NULL a 'P' is required; it receives the bottom-centre
 * of that cell, i.e. where Bernie's feet go. Returns false on malformed input
 * (the map is left freed).
 */
bool tilemap_load_ascii(TileMap *map, const char *const *rows, int row_count,
                        Vec2 *spawn);

/* Tile at a cell; anything outside the map reads as TILE_EMPTY. */
TileType tilemap_get(const TileMap *map, int col, int row);

/* Writes a cell; coordinates outside the map are ignored. */
void tilemap_set(TileMap *map, int col, int row, TileType type);

bool tile_type_is_solid(TileType type);

/*
 * A one-way tile (TILE_SHELF) is a floor from above only: not solid for anything that asks "is it solid" (walls,
 * ceilings, projectiles, enemies, the camera, level generation), it holds up a body that comes down onto it from
 * above (physics_move) and nothing else, so he walks under it, jumps up through it and stands on it. Rooms use it
 * for furniture he can walk in front of but also stand on (the kitchen's counter).
 */
bool tile_type_is_one_way(TileType type);

/* True when the cell holds a body up from above: solid, or one-way (out of the map's sides: the walls). */
bool tilemap_is_support(const TileMap *map, int col, int row);

/*
 * True when something in `rect` could hold a falling body whose feet are at the rect's top: a solid tile, or a
 * one-way tile whose top lies at or under that edge (one already passed does not count). Used to see a landing coming.
 */
bool tilemap_rect_has_support(const TileMap *map, Rect rect);
bool tile_type_is_breakable(TileType type);

/*
 * True when the cell is ground with snow on top: ground that has no ground
 * above it. Only this kind of surface has snow Bernie can scoop up (bricks and
 * presents do not), and it is drawn with the snow cap.
 */
bool tilemap_is_snowy(const TileMap *map, int col, int row);

/* Collision query for one cell, including the world-bounds rules above. */
bool tilemap_is_solid(const TileMap *map, int col, int row);

/* True when `rect` overlaps any solid cell. Touching edges do not count. */
bool tilemap_rect_is_blocked(const TileMap *map, Rect rect);

/*
 * Turns every breakable cell overlapped by `rect` into empty space and returns
 * how many were destroyed. The first `capacity` of them are written to
 * `broken` (which may be NULL when the caller does not need them).
 */
int tilemap_break_in_rect(TileMap *map, Rect rect, TileCell *broken,
                          int capacity);

/* Like tilemap_break_in_rect, but for the Snow Fort's cracked snow-brick walls (TILE_CRACKED), which no fist breaks: only the Holly Shield's dash does. */
int tilemap_smash_cracked_in_rect(TileMap *map, Rect rect, TileCell *broken, int capacity);

/* The falls' frost wall (TILE_FROST_WALL): every frost tile `rect` overlaps goes, with all of its column's run above and below (the door is walked upright). Counted and listed as above. */
int tilemap_break_frost_in_rect(TileMap *map, Rect rect, TileCell *broken, int capacity);

/* Map height in pixels (used to detect falling out of the world). */
float tilemap_pixel_height(const TileMap *map);

/*
 * Index of the first / last cell a span touches along one axis.
 * `lo` is the span's low edge, `hi` its high edge; a span ending exactly on a
 * cell boundary does not touch the next cell.
 */
int tile_first_overlapped(float lo);
int tile_last_overlapped(float hi);

#endif /* BERNIE_TILEMAP_H */
