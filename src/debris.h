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

#include "geometry.h"
#include "rng.h"
#include "tilemap.h"
#include "tuning.h"

typedef struct Debris {
    bool active;
    TileType tile;      /* the block this came from (selects the art) */
    int piece_col;      /* which cell of the DEBRIS_GRID x DEBRIS_GRID split */
    int piece_row;
    Vec2 pos;           /* centre of the piece, in pixels */
    Vec2 vel;
    float spin;         /* quarter turns per second; sign is the direction */
    float age;          /* seconds since the block broke */
} Debris;

typedef struct DebrisPool {
    Debris items[MAX_DEBRIS];
    Rng rng;
} DebrisPool;

/* Empties the pool and reseeds its generator. */
void debris_pool_clear(DebrisPool *pool);

/*
 * Shatters the tile at (col, row). Returns how many pieces were created; fewer
 * than DEBRIS_GRID^2 when the pool is nearly full.
 */
int debris_burst_tile(DebrisPool *pool, int col, int row, TileType type);

int debris_pool_active_count(const DebrisPool *pool);

/* Advances every active piece by one tick. */
void debris_pool_update(DebrisPool *pool);

/* Quarter turns (0-3) a piece has rotated by; drives the tumbling art. */
int debris_quarter_turns(const Debris *debris);

#endif /* BERNIE_DEBRIS_H */
