/*
 * fort_props.[ch] - What is scattered over the Snow Fort: the ground detail and the wall hangings that make it a place where soldiers live (the user's brief, 2026-12-20: "ground detail: snowball
 * piles, shovels, buckets, sleds, snow sculptures, a 'keep out' sign, tally marks, heraldry, footprints and drag marks leading to the cells", "wall torches marking safe areas", "weapon racks, training
 * dummies" in the courtyard).
 *
 * Every prop is a picture (nothing solid: he walks in front of it). Where each kind stands is a rule: the courtyard has the dummies and the racks; the stair up into the maze has the KEEP OUT sign;
 * the dungeon's cells have the tally marks and the footprints and drag marks that lead to them; the walls have heraldry; ground detail lies along every open stretch. TORCHES hang on the walls along the
 * whole way and only where the way is calm: no icicle cluster, no catapult, no spikes and no pit within FORT_TORCH_CLEAR_COLS of one (the brief's "marking safe areas"). Each kind is placed from a stream
 * of its own, so none moves another. No SDL.
 */
#ifndef BERNIE_FORT_PROPS_H
#define BERNIE_FORT_PROPS_H

#include <stdbool.h>
#include <stdint.h>

#include "core/tuning.h"
#include "world/tilemap.h"

typedef enum FortPropKind {
    FORT_PROP_SNOWBALLS,        /* a pyramid of snowballs by a catapult's ammunition crate */
    FORT_PROP_SHOVEL,
    FORT_PROP_BUCKET,
    FORT_PROP_SLED,
    FORT_PROP_KEEP_OUT,         /* the sign at the stair into the maze */
    FORT_PROP_TALLY,            /* scratches on a dungeon wall: a prisoner's days */
    FORT_PROP_STANDARD,         /* the Baron's red standard on a wooden pole planted in the ground */
    FORT_PROP_FOOTPRINTS,       /* and the drag marks, leading to the cells */
    FORT_PROP_DUMMY,            /* a training dummy (the courtyard) */
    FORT_PROP_RACK,             /* a weapon rack (the courtyard) */
    FORT_PROP_TORCH,            /* a lamp on a wooden pole planted in the ground: it marks a calm stretch */
    FORT_PROP_KIND_COUNT
} FortPropKind;

typedef struct FortProp {
    bool active;
    FortPropKind kind;
    float x;                    /* its middle */
    float y;                    /* the floor it stands on (px) */
    int variant;
} FortProp;

#define FORT_PROP_VARIANTS 3

typedef struct FortPropField {
    FortProp items[MAX_FORT_PROPS];
    int count;
} FortPropField;

void fort_props_clear(FortPropField *props);

/* Adds one. False when full or NULL. */
bool fort_props_add(FortPropField *props, FortPropKind kind, float x, float y, int variant);

int fort_props_count(const FortPropField *props, FortPropKind kind);

/*
 * Scatters `kind` over columns `first_col`..`last_col`, `gap_min`..`gap_max` columns apart, each on the firm floor at its column and only where the floor is level for three (a stream of its own from
 * `seed` and `kind`). Wall kinds (heraldry, torches, tally marks) stand on the floor too: the painter lifts them. Returns how many.
 */
int fort_props_scatter(FortPropField *props, const TileMap *map, uint32_t seed, FortPropKind kind, int first_col, int last_col, int gap_min, int gap_max);

/*
 * The torches, which mark the calm stretches: like fort_props_scatter, but a column is refused when one of the `hazard_cols` (an icicle cluster, a catapult, a spike row) is within
 * FORT_TORCH_CLEAR_COLS of it or when there is no floor under any column within that many of it (a pit or a moat).
 */
int fort_props_scatter_torches(FortPropField *props, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_min, int gap_max, const int *hazard_cols, int hazard_count);

#endif /* BERNIE_FORT_PROPS_H */
