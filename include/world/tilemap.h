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
 *   '.' empty   '#' ground   'B' brick   'X' present   'H' ladder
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
