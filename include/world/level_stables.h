/*
 * level_stables.[ch] - What makes a level Reindeer Stables (stage 11, the user's brief of 2026-12-20).
 *
 * The same generator lays the floor (flat runs, pits, blocks as feed bins and stall tops, bars as rafter beams, steps) and this file shapes it into the brief's parts, as SHARES of the level
 * because a level is generated, never fixed: the Stable Yard (the snowy courtyard: fences and troughs as blocks, a pit or two), the Main Stall Hall (timber floor, stall tops and rafters,
 * the stalls with the trapped calves), the Hayloft Climb (laid in once: a stretch of the hall's floor with a loft deck four rows over it, ladders up, hay-bale stacks on the deck, the Golden Reins
 * on a peg at its far end), the Paddock Run (open air, gaps and ring anchors) and the last run to the paddock gates and the pole. Everything it adds is placed after the layout, each part from
 * its own random stream, so none moves another.
 */
#ifndef BERNIE_LEVEL_STABLES_H
#define BERNIE_LEVEL_STABLES_H

#include "world/level_hazards.h"

typedef enum StablesZone {
    STABLES_ZONE_YARD,
    STABLES_ZONE_HALL,          /* the barn: the Main Stall Hall, the hayloft inside it */
    STABLES_ZONE_PADDOCK,
    STABLES_ZONE_EXIT,
    STABLES_ZONE_COUNT
} StablesZone;

/* The part of a `length_cols` level that column `col` is in. */
StablesZone stables_zone_at(int col, int length_cols);

/* How often `kind` is picked at the builder's column, from its plain weight `base`: each part of the stables favours other hazards. */
int stables_scale_weight(const Builder *b, HazardKind kind, int base);

/* True when the hayloft is due: the share is reached, it has not been laid and it fits with a landing after it. */
bool stables_loft_due(const Builder *b, const StablesLayout *layout, int limit);

/* Lays the hayloft's stretch: the floor comes down to the base, then runs flat for STABLES_LOFT_COLS (the deck is laid over it by carve_stables). */
void stables_emit_loft(Builder *b, StablesLayout *layout);

/* Records where the last run begins. */
void stables_emit_exit(Builder *b, StablesLayout *layout);

/* Turns the laid-out `level` into the stables. */
void carve_stables(Level *level, const LevelParams *p, uint32_t seed);

#endif /* BERNIE_LEVEL_STABLES_H */
