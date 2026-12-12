/*
 * level_workshop.[ch] - What makes a level the Elf Workshop (stage 6, the user's brief of 2026-12-11).
 *
 * The same generator lays the floor (flat runs, pits, steps and blocks as crates) and this file shapes it into the brief's five parts, as SHARES of the level because a level
 * is generated, never fixed: the Loading Dock (crates and the first belts), Assembly Line Alley (long belts both ways, pits to time), the Pipe Loft (a climb), the Paint and
 * Packing Hall (a gallery over a flat floor: the optional route, with the Clockwork Yo-Yo at its end), the Boiler Hall Gantry (pits over the furnace, crossed on catwalks) and
 * the final belt out. Everything it adds is placed after the layout, each part from its own random stream, so none moves another.
 */
#ifndef BERNIE_LEVEL_WORKSHOP_H
#define BERNIE_LEVEL_WORKSHOP_H

#include "world/level_hazards.h"

typedef enum WorkshopZone {
    WORKSHOP_ZONE_DOCK,
    WORKSHOP_ZONE_ALLEY,
    WORKSHOP_ZONE_LOFT,
    WORKSHOP_ZONE_HALL,
    WORKSHOP_ZONE_BOILER,
    WORKSHOP_ZONE_EXIT,
    WORKSHOP_ZONE_COUNT
} WorkshopZone;

/* The part of a `length_cols` level that column `col` is in, given where the hall has been laid (layout->hall_first, 0 while it has not). */
WorkshopZone workshop_zone_at(int col, int length_cols, const WorkshopLayout *layout);

/* How often `kind` is picked at the builder's column, from its plain weight `base`: each part of the workshop favours other hazards. */
int workshop_scale_weight(const Builder *b, HazardKind kind, int base);

/* True when the hall is due: the builder has reached its share, it has not been laid yet, and it fits before column `limit` with a landing after it. */
bool workshop_hall_due(const Builder *b, const WorkshopLayout *layout, int limit);

/* Lays the hall's flat floor at the base height (WORKSHOP_HALL_COLS long) and notes where it and the boiler hall after it begin. */
void workshop_emit_hall(Builder *b, WorkshopLayout *layout);

/* Notes where the final belt begins (the floor drops to the base and runs flat to the end). */
void workshop_emit_exit(Builder *b, WorkshopLayout *layout);

/* Turns the laid-out `level` into the workshop. */
void carve_workshop(Level *level, const LevelParams *p, uint32_t seed);

#endif /* BERNIE_LEVEL_WORKSHOP_H */
