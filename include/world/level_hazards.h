/*
 * level_hazards.[ch] - The ground hazards (pits, steps, blocks, bars) and the
 *   flat stretches between them, with the floating bricks and presents on the
 *   long ones.
 */
#ifndef BERNIE_LEVEL_HAZARDS_H
#define BERNIE_LEVEL_HAZARDS_H

#include "world/level_builder.h"

typedef enum HazardKind {
    HAZARD_PIT,
    HAZARD_STEP,
    HAZARD_BLOCK,
    HAZARD_BAR,
    HAZARD_LAVA_FIELD,  /* the cave's wide lava pit, crossed on stones (cave levels only: weight 0 elsewhere) */
    HAZARD_THIN_ICE,    /* the lake's patch of ice over the water (lake levels only) */
    HAZARD_CREVASSE,    /* Blizzard Pass's wide cut in the floor, crossed on a rope bridge, ice floes or crumbling ledges (pass levels only) */
    HAZARD_KIND_COUNT,
    HAZARD_NONE = HAZARD_KIND_COUNT
} HazardKind;

typedef struct Hazard {
    HazardKind kind;
    int cols;           /* columns it occupies (0 for a step) */
    int rows;           /* block height */
    int delta;          /* step: change in elevation, up positive */
    TileType tile;      /* block material */
} Hazard;

void emit_flat(Builder *b, int count, bool allow_overhead);

Hazard plan_hazard(Builder *b);

void emit_hazard(Builder *b, const Hazard *h);

#endif /* BERNIE_LEVEL_HAZARDS_H */
