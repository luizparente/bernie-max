/*
 * level_falls.[ch] - What makes a level Arctic Falls (stage 13 on the map, the user's brief of 2026-12-20).
 *
 * The same generator lays the floor (flat runs, blocks as huts and sleds, bars as drying racks, thin ice) and this file shapes it into the brief's parts, as SHARES of the level because a level
 * is generated, never fixed: the Ice Shelf Approach (a frozen coast of glazed ice with cracked plates), the Fishing Camp (a flat of snow among huts and racks, the Narwhal Harpoon lashed to a sled at
 * its far end), the Cascade Climb (laid in once: two walls of frozen waterfall, each with a small ice ledge to hop up by, and behind the first the Falls Cave, closed by a cracked wall that only the
 * charged harpoon opens), the Rapids Crossing (wide gaps of water crossed on ice slabs, cracked plates and drifting floes, at the head of the falls) and the last run to the pole on the far shore.
 * Everything it adds is placed after the layout, each part from its own random stream, so none moves another.
 */
#ifndef BERNIE_LEVEL_FALLS_H
#define BERNIE_LEVEL_FALLS_H

#include "world/level_hazards.h"

typedef enum FallsZone {
    FALLS_ZONE_SHELF,
    FALLS_ZONE_CAMP,
    FALLS_ZONE_CLIMB,       /* the stretch before the walls (the climb itself is laid in by falls_emit_climb) */
    FALLS_ZONE_RAPIDS,
    FALLS_ZONE_EXIT,
    FALLS_ZONE_COUNT
} FallsZone;

/* The part of a `length_cols` level that column `col` is in. */
FallsZone falls_zone_at(int col, int length_cols);

/* How often `kind` is picked at the builder's column, from its plain weight `base`: each part favours other hazards. */
int falls_scale_weight(const Builder *b, HazardKind kind, int base);

/* True when the climb is due: the builder has reached its share, it has not been laid, and it fits with a landing after. */
bool falls_climb_due(const Builder *b, const FallsLayout *layout, int limit);

/* Lays the climb: a hung ledge and the first wall, a ledge, a hung ledge and the second wall, the top, then the drop to the rapids' level. */
void falls_emit_climb(Builder *b, FallsLayout *layout);

/* Records where the last run begins. */
void falls_emit_exit(Builder *b, FallsLayout *layout);

/* A wide gap of water at the builder's column, crossed on ice slabs, cracked plates (FALLS_CRACK_SECONDS) or snow bridges (planks he can jump up through). */
void falls_emit_gap(Builder *b, int cols);

/* Turns the laid-out `level` into Arctic Falls. */
void carve_falls(Level *level, const LevelParams *p, uint32_t seed);

#endif /* BERNIE_LEVEL_FALLS_H */
