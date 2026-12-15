/*
 * level_pass.[ch] - What makes a level Blizzard Pass (stage 7, the user's brief of 2026-12-14).
 *
 * The same generator lays the floor (flat runs, pits, steps, blocks as frozen rocks and bars as overhangs) and this file shapes it into the brief's parts, as SHARES of the
 * level because a level is generated, never fixed: the Moonlit Approach (a wide snowfield, the Winter Staff planted at its end), Bone Ravine (crevasses, narrow
 * rocky steps, archers on the ledges), the Avalanche Slope (down to a valley and up again, laid in once: the snowballs roll here), the Frozen Graveyard (a flat laid in once with
 * the optional route over it: five frozen travelers), the Summit Ridge (every creature, crevasses, snowballs back to back) and the last run up to the pole, where the wind dies.
 * Everything it adds is placed after the layout, each part from its own random stream, so none moves another.
 */
#ifndef BERNIE_LEVEL_PASS_H
#define BERNIE_LEVEL_PASS_H

#include "world/level_hazards.h"

typedef enum PassZone {
    PASS_ZONE_APPROACH,
    PASS_ZONE_RAVINE,
    PASS_ZONE_SLOPE,
    PASS_ZONE_GRAVEYARD,
    PASS_ZONE_SUMMIT,
    PASS_ZONE_EXIT,
    PASS_ZONE_COUNT
} PassZone;

/* The part of a `length_cols` level that column `col` is in, given what has been laid in (the slope and the graveyard, 0 while they have not been). */
PassZone pass_zone_at(int col, int length_cols, const PassLayout *layout);

/* How often `kind` is picked at the builder's column, from its plain weight `base`: each part of the pass favours other hazards. */
int pass_scale_weight(const Builder *b, HazardKind kind, int base);

/* True when the slope is due: the builder has reached its share, it has not been laid, and it fits before column `limit` with a landing after it. */
bool pass_slope_due(const Builder *b, const PassLayout *layout, int limit);

/* Lays the slope: up to the shoulder, down the steps to the valley, along it and up again (PASS_SLOPE_COLS at the most). */
void pass_emit_slope(Builder *b, PassLayout *layout);

/* True when the graveyard is due: the slope is behind, the share is reached and it fits with a landing. */
bool pass_graveyard_due(const Builder *b, const PassLayout *layout, int limit);

/* Lays the graveyard's flat floor at the base height. */
void pass_emit_graveyard(Builder *b, PassLayout *layout);

/* Lays the last run: a stair up to the crest (so the pole stands on the summit) and flat to the end. */
void pass_emit_exit(Builder *b, PassLayout *layout);

/* A crevasse `cols` wide at the builder's column: nothing in the floor, but a rope bridge, ice floes or crumbling ledges across it. */
void pass_emit_crevasse(Builder *b, int cols);

/* Turns the laid-out `level` into the pass. */
void carve_pass(Level *level, const LevelParams *p, uint32_t seed);

#endif /* BERNIE_LEVEL_PASS_H */
