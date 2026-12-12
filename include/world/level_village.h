/*
 * level_village.[ch] - What makes a level Gingerbread Village (stage 5, the user's brief of 2026-12-11).
 *
 * The same generator lays the street (flat runs, syrup pits, steps and blocks as houses, wide syrup fields) and this file shapes it into the
 * brief's five parts, as SHARES of the level because a level is generated, never fixed: the Frosted Gate, Main Street Rooftops (more steps and
 * houses), the Licorice Underpass (a roofed tunnel on the street, with a rooftop route over it), Syrup Falls (wide syrup fields) and the
 * Baron's Foundry Gate (a steaming corridor into the boss arena that ends the level: there is no pole). Everything the village adds is placed
 * after the layout, each part from its own random stream, so none moves another.
 */
#ifndef BERNIE_LEVEL_VILLAGE_H
#define BERNIE_LEVEL_VILLAGE_H

#include "world/level_hazards.h"

typedef enum VillageZone {
    VILLAGE_ZONE_GATE,          /* the Frosted Gate: full pace from the first step */
    VILLAGE_ZONE_ROOFTOPS,      /* Main Street Rooftops: vertical */
    VILLAGE_ZONE_UNDERPASS,     /* the Licorice Underpass and the street after it */
    VILLAGE_ZONE_FALLS,         /* Syrup Falls: wide syrup fields */
    VILLAGE_ZONE_FOUNDRY,       /* the foundry's gate and the arena (nothing is generated here: it is built) */
    VILLAGE_ZONE_COUNT
} VillageZone;

/* The part of a `length_cols` level that column `col` is in. */
VillageZone village_zone_at(int col, int length_cols);

/* How often `kind` is picked at the builder's column, from its plain weight `base`: each part of the village favours other hazards. */
int village_scale_weight(const Builder *b, HazardKind kind, int base);

/* True when the underpass is due (the builder has reached its share and it has not been laid yet). */
bool village_underpass_due(const Builder *b, const VillageLayout *layout);

/* Lays the underpass on the street (the floor drops to the base, a flat run of VILLAGE_UNDERPASS_COLS, a landing after it) and notes where. */
void village_emit_underpass(Builder *b, VillageLayout *layout);

/* True when Syrup Falls is due: the builder has reached its share and its landing has not been laid yet. */
bool village_falls_due(const Builder *b, const VillageLayout *layout);

/* Lays the landing at the start of Syrup Falls: the street drops to the base (syrup only lies on it, never under a roof or a step) and notes where. */
void village_emit_falls(Builder *b, VillageLayout *layout);

/* Lays the end: the floor drops to the base and runs flat, the gate and the arena at its end, and notes where. */
void village_emit_foundry(Builder *b, VillageLayout *layout);

/* Turns the laid-out `level` into the village: the tunnel's roof and its steps up, the gate and the arena. */
void carve_village(Level *level, const LevelParams *p, uint32_t seed);

#endif /* BERNIE_LEVEL_VILLAGE_H */
