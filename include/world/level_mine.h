/*
 * level_mine.[ch] - What makes a level Abandoned Mine (stage 8, the user's brief of 2026-12-18).
 *
 * The same generator lays the floor (flat runs, shaft gaps as pits, steps, blocks as boulders and crates, bars as low beams) and this file shapes it into the brief's parts, as SHARES
 * of the level because a level is generated, never fixed: the Timber Tunnels (narrow shored-up passages), the Rail Run (a flat of track at the base: he rides a runaway cart, the Miner's
 * Torch hangs in a bracket in the bay at its end), the Gilded Cavern (a raised floor, laid in once, with the Flooded Gallery hollowed out under it), the tunnels again, and the Deep Shaft (a pit
 * climbed on tiers of scaffold, one row higher each, up to the surface bank where the lift cage and the pole stand). Everything it adds is placed after the layout, each part
 * from its own random stream, so none moves another.
 */
#ifndef BERNIE_LEVEL_MINE_H
#define BERNIE_LEVEL_MINE_H

#include "world/level_hazards.h"

typedef enum MineZone {
    MINE_ZONE_TUNNELS,          /* Timber Tunnels, and the tunnels that follow the rail run */
    MINE_ZONE_RAIL,
    MINE_ZONE_GILDED,
    MINE_ZONE_APPROACH,         /* between the cavern and the shaft */
    MINE_ZONE_SHAFT,
    MINE_ZONE_EXIT,
    MINE_ZONE_COUNT
} MineZone;

/* The part of a `length_cols` level that column `col` is in, given what has been laid in. */
MineZone mine_zone_at(int col, int length_cols, const MineLayout *layout);

/* How often `kind` is picked at the builder's column, from its plain weight `base`: each part of the mine favours other hazards. */
int mine_scale_weight(const Builder *b, HazardKind kind, int base);

/* True when the rail run is due: the builder has reached its share, it has not been laid, and it fits (with its bay and a landing) before column `limit`. */
bool mine_rail_due(const Builder *b, const MineLayout *layout, int limit);

/* Lays the boarding flat at the base and begins the rail run: the generator's hazards follow, as rail hazards, until the run is long enough. */
void mine_emit_rail_start(Builder *b, MineLayout *layout);

/* True when the rail run has gone on long enough and the torch's bay is due. */
bool mine_bay_due(const Builder *b, const MineLayout *layout);

/* Lays the bay: flat, at the base, where the cart stops and the torch hangs. */
void mine_emit_bay(Builder *b, MineLayout *layout);

/* True when the Gilded Cavern is due: the rail run is behind, and it fits with a landing. */
bool mine_gilded_due(const Builder *b, const MineLayout *layout, int limit);

/* Lays the cavern: a ramp up a row at a time, the raised flat, and a ramp down. */
void mine_emit_gilded(Builder *b, MineLayout *layout);

/* True when the Deep Shaft is due. */
bool mine_shaft_due(const Builder *b, const MineLayout *layout, int limit);

/* Lays the shaft: a pit (the tiers are scaffolds made in carve_mine) and the surface bank after it. */
void mine_emit_shaft(Builder *b, MineLayout *layout);

/* The first column of the gallery's hatch at the cavern's start (side 0) or its end (side 1), MINE_HATCH_COLS wide; 0 when there is no gallery. */
int mine_hatch_col(const MineLayout *layout, int side);

/* Turns the laid-out `level` into the mine. */
void carve_mine(Level *level, const LevelParams *p, uint32_t seed);

#endif /* BERNIE_LEVEL_MINE_H */
