/*
 * debris.h - Fragments flying off a shattered block.
 *
 * Purely visual: pieces never collide with anything. A broken tile splits into
 * DEBRIS_GRID x DEBRIS_GRID square pieces cut from the tile's own art. They pop
 * upward and outward, tumble in quarter turns and fall under the world's
 * gravity until they expire. Randomness comes from a seeded generator inside
 * the pool, so the simulation stays deterministic and testable.
 */
#ifndef BERNIE_DEBRIS_H
#define BERNIE_DEBRIS_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/rng.h"
#include "world/tilemap.h"
#include "core/tuning.h"

/* What a piece was cut from. */
typedef enum DebrisSource {
    DEBRIS_FROM_TILE,   /* a block: DEBRIS_GRID x DEBRIS_GRID pieces */
    DEBRIS_FROM_CANE    /* a candy cane: CANE_PIECE_COLS x CANE_PIECE_ROWS */
} DebrisSource;

typedef struct Debris {
    bool active;
    DebrisSource source;
    TileType tile;      /* the block this came from (selects the art) */
    int piece_col;      /* which cell of the grid the thing was split into */
    int piece_row;
    Vec2 pos;           /* centre of the piece, in pixels */
    Vec2 vel;
    float spin;         /* quarter turns per second; sign is the direction */
    float age;          /* seconds since the block broke */
} Debris;

enum { DEBRIS_PRESENT_LOG = 16 };

typedef struct DebrisPool {
    Debris items[MAX_DEBRIS];
    Rng rng;
    Vec2 presents[DEBRIS_PRESENT_LOG];  /* where presents have broken, not yet taken */
    int present_count;
} DebrisPool;

/* Empties the pool and reseeds its generator. */
void debris_pool_clear(DebrisPool *pool);

/*
 * Shatters the tile at (col, row). Returns how many pieces were created; fewer
 * than DEBRIS_GRID^2 when the pool is nearly full.
 */
int debris_burst_tile(DebrisPool *pool, int col, int row, TileType type);

/*
 * Shatters a candy cane standing upright with its middle at `centre`, into
 * CANE_PIECE_COLS x CANE_PIECE_ROWS pieces. Returns how many were created.
 */
int debris_burst_cane(DebrisPool *pool, Vec2 centre);

/*
 * Shattering a present is also written down, for whoever has to act on it (the
 * game drops coins): the middle of the block. Writes up to `capacity` of the
 * presents broken since the last call into `out`, forgets them and returns how
 * many. (A full log forgets the newest.)
 */
int debris_take_present_breaks(DebrisPool *pool, Vec2 *out, int capacity);

int debris_pool_active_count(const DebrisPool *pool);

/* Advances every active piece by one tick. */
void debris_pool_update(DebrisPool *pool);

/* Quarter turns (0-3) a piece has rotated by; drives the tumbling art. */
int debris_quarter_turns(const Debris *debris);

#endif /* BERNIE_DEBRIS_H */
