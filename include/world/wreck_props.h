/*
 * wreck_props.[ch] - What is scattered over the Icebound Wreck: the ground detail that makes it a wrecked ship, and the scenery that marks the way.
 *
 * Every prop is a picture standing on the planks or the ice (nothing solid: he walks in front of it): spilled coins and goblets, cutlasses and flintlock pistols, torn sails and coiled
 * ropes stiff with frost, rum casks, tattered maps, a frozen treasure chest left open, a dead deck cannon, pirate flags and hanging lanterns (a warm light, and a perch for a ghost parrot),
 * the SHIP'S WHEEL where the Ghost Bow stands beside it, and the SHIP'S BELLS: a bell rings when he passes it (the one prop that moves on its own: `wreck_props_update`) and
 * its note is the same for as long as he stays within WRECK_BELL_RANGE_PX; it rings again when he has gone away and come back. Placed from streams of their own, so none moves another. No SDL.
 */
#ifndef BERNIE_WRECK_PROPS_H
#define BERNIE_WRECK_PROPS_H

#include <stdbool.h>
#include <stdint.h>

#include "core/tuning.h"
#include "world/tilemap.h"

typedef enum WreckPropKind {
    WPROP_COINS,            /* a spill of gold doubloons frozen in the ice */
    WPROP_GOBLET,           /* a jewelled goblet */
    WPROP_CUTLASS,          /* a broken cutlass stuck in the planks */
    WPROP_PISTOL,           /* a flintlock pistol */
    WPROP_SAIL,             /* a torn sail */
    WPROP_ROPE,             /* a coil of rope stiff with frost */
    WPROP_CASK,             /* a rum cask */
    WPROP_MAP,              /* a tattered map */
    WPROP_CHEST,            /* a treasure chest left open and frozen over (scenery: the real ones are the gift boxes) */
    WPROP_FLAG,             /* a pirate flag on a pole: in front of him, flapping */
    WPROP_LANTERN,          /* a lantern on a post: a small warm light */
    WPROP_BELL,             /* the ship's bell: rings when he passes */
    WPROP_CANNON,           /* a dead deck cannon */
    WPROP_WHEEL,            /* the ship's wheel */
    WPROP_KIND_COUNT
} WreckPropKind;

typedef struct WreckProp {
    bool active;
    WreckPropKind kind;
    float x;                /* its middle */
    float y;                /* the planks it stands on (px) */
    int variant;            /* which of WRECK_PROP_VARIANTS */
    float ring;             /* a bell's: seconds since it was rung (0 = at rest) */
    bool armed;             /* a bell's: it will ring when he comes near */
} WreckProp;

enum {
    WRECK_PROP_EVENT_BELL = 1   /* a bell has just begun to ring: the sound of it */
};

typedef struct WreckPropField {
    WreckProp items[MAX_WRECK_PROPS];
    int count;
    uint8_t events;             /* of the last tick (wreck_props_update clears them) */
} WreckPropField;

void wreck_props_clear(WreckPropField *props);

/* Adds one. False when full. */
bool wreck_props_add(WreckPropField *props, WreckPropKind kind, float x, float y, int variant);

/*
 * Scatters `kind` along columns `first_col`..`last_col`, `gap_min`..`gap_max` columns apart, each on the firm floor at its column (a stream of its own from `seed` and `kind`). A
 * lantern, a flag, a bell and a cannon stand only where the floor is flat for three columns with open air over it. Returns how many.
 */
int wreck_props_scatter(WreckPropField *props, const TileMap *map, uint32_t seed, WreckPropKind kind, int first_col, int last_col, int gap_min, int gap_max);

/* One tick, with his middle: a bell he is near begins to ring, the rung ones swing on and settle. */
void wreck_props_update(WreckPropField *props, float target_x, float target_y);

/* 0 .. 1: how hard the bell is swinging now (1 just rung, easing to 0). */
float wreck_bell_swing(const WreckProp *prop);

int wreck_props_count(const WreckPropField *props, WreckPropKind kind);

#endif /* BERNIE_WRECK_PROPS_H */
