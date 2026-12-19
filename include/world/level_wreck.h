/*
 * level_wreck.[ch] - What makes a level the Icebound Wreck (stage 9, the user's brief of 2026-12-18).
 *
 * The same generator lays the floor (flat runs, pits, blocks as cargo and bars as rails) and this file shapes it into the brief's parts, as SHARES of the level because a level is generated,
 * never fixed: the Frozen Bay (a wide shelf of ice, water gaps, floes and cracked plates, the first crabs in view), the gangway and the Listing Deck (two rows up, glazed planks, the list, the
 * rolling cargo, deck cannons; the Ghost Bow beside the ship's wheel at its end), the Rigging (the deck one row higher, a lid over the Flooded Hold laid in once: a pool at each hatch, trapped deckhands in the
 * crawl spaces; rope nets and hoists up to the yardarms, rings and ghosts), the Captain's Stern (the cracked quarterdeck) and the last run to the pole. Everything it adds is placed after the layout,
 * each part from its own random stream, so none moves another.
 */
#ifndef BERNIE_LEVEL_WRECK_H
#define BERNIE_LEVEL_WRECK_H

#include "world/level_hazards.h"

typedef enum WreckZone {
    WRECK_ZONE_BAY,
    WRECK_ZONE_DECK,
    WRECK_ZONE_RIGGING,
    WRECK_ZONE_STERN,
    WRECK_ZONE_EXIT,
    WRECK_ZONE_COUNT
} WreckZone;

/* The part of a `length_cols` level that column `col` is in. */
WreckZone wreck_zone_at(int col, int length_cols);

/* How often `kind` is picked at the builder's column, from its plain weight `base`: each part of the wreck favours other hazards. */
int wreck_scale_weight(const Builder *b, HazardKind kind, int base);

/* True when the gangway is due: the builder has reached the deck's share, it has not been laid, and the deck fits after it. */
bool wreck_gangway_due(const Builder *b, const WreckLayout *layout, int limit);

/* Lays the gangway: two steps up from the bay's ice to the deck. */
void wreck_emit_gangway(Builder *b, WreckLayout *layout);

/* True when the hold is due: the gangway is behind, the share is reached and it fits with its ramps and a landing. */
bool wreck_hold_due(const Builder *b, const WreckLayout *layout, int limit);

/* Lays the Flooded Hold: a ramp up to the lid's height, the lid over the hold with a hatch between its stretches, the hold's floor and a pool under each hatch. */
void wreck_emit_hold(Builder *b, WreckLayout *layout);

/* Records where the last run begins. */
void wreck_emit_exit(Builder *b, WreckLayout *layout);

/* A wide gap of water at the builder's column, crossed on ice floes, cracked plates that fall WRECK_CRACK_SECONDS after the first step, or floating barrels. */
void wreck_emit_floes(Builder *b, int cols);

/* A hatch `cols` wide in a deck standing over the base: it opens onto a plate WRECK_HATCH_PLATE_ROWS thick, with a rope net up. */
void wreck_emit_hatch(Builder *b, int cols);

/* Turns the laid-out `level` into the wreck. */
void carve_wreck(Level *level, const LevelParams *p, uint32_t seed);

#endif /* BERNIE_LEVEL_WRECK_H */
