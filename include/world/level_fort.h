/*
 * level_fort.[ch] - What makes a level the Snow Fort (stage 11, the user's brief of 2026-12-20).
 *
 * The same generator lays the floor (flat runs, pits, blocks as ice-block barricades and bars as snow walls) and this file shapes it into the brief's five parts, as SHARES of the level because
 * a level is generated, never fixed: the Outer Ramparts (open snow, barricades, moats crossed on floes, crumbling ledges, a drawbridge or a sliding ice block), the Gatehouse Courtyard (flat, wide,
 * guarded, the Holly Shield on its rack at the far end), the Ice Maze Corridors (a stair up, then a roofed run of snow brick over the dungeon's cells, hatches down to them), the Battlement Run
 * (the wall-walk three rows up, gaps between the towers) and the Keep Ascent (down into the inner ward and up three tiers to the roof, where the pole stands). Everything it adds is placed after the
 * layout, each part from its own random stream, so none moves another.
 */
#ifndef BERNIE_LEVEL_FORT_H
#define BERNIE_LEVEL_FORT_H

#include "world/level_hazards.h"

typedef enum FortZone {
    FORT_ZONE_RAMPARTS,
    FORT_ZONE_COURTYARD,
    FORT_ZONE_MAZE,
    FORT_ZONE_BATTLEMENT,
    FORT_ZONE_KEEP,
    FORT_ZONE_EXIT,
    FORT_ZONE_COUNT
} FortZone;

/* The part of a `length_cols` level that column `col` is in. */
FortZone fort_zone_at(int col, int length_cols);

/* How often `kind` is picked at the builder's column, from its plain weight `base`: each part of the fort favours other hazards. */
int fort_scale_weight(const Builder *b, HazardKind kind, int base);

/* True when the maze is due: the share is reached, it has not been laid, and the stair, the lid and a landing fit before the limit. */
bool fort_maze_due(const Builder *b, const FortLayout *layout, int limit);

/* Lays the stair up, the roof and lid of the maze, the dungeon under it and a hatch between each two stretches. */
void fort_emit_maze(Builder *b, FortLayout *layout);

/* True when the keep is due: the maze is behind, the share is reached, it has not been laid, and it fits. */
bool fort_keep_due(const Builder *b, const FortLayout *layout, int limit);

/* Lays the Keep Ascent from the builder's column to `limit`: down into the inner ward, then up FORT_KEEP_TIERS tiers. */
void fort_emit_keep(Builder *b, FortLayout *layout, int limit);

/* Records where the last run begins. */
void fort_emit_exit(Builder *b, FortLayout *layout);

/* A wide moat at the builder's column, crossed on ice floes, crumbling ledges, a drawbridge or a sliding ice block (carve_fort adds the last two's machines). */
void fort_emit_moat(Builder *b, int cols);

/* Turns the laid-out `level` into the fort. */
void carve_fort(Level *level, const LevelParams *p, uint32_t seed);

#endif /* BERNIE_LEVEL_FORT_H */
