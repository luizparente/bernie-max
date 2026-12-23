/*
 * hot_props.[ch] - The Hot Springs' furniture and ground detail: buckets, ladles and towels, stacked stones, wet footprints, painted signs and the Baron's warning flags, lantern posts, bamboo
 * spouts and stalks, the striped bamboo pipe of a warp, lever boxes, snowy pines, the old bathhouse's front, the veil of steam over the cave spring, the bun coins, the charms and the sleigh runner. Scenery: what
 * each does (a warp, a lever) is another file's when the rules come. No SDL.
 */
#ifndef BERNIE_HOT_PROPS_H
#define BERNIE_HOT_PROPS_H

#include <stdbool.h>

#include "core/tuning.h"

typedef enum HotPropKind {
    HPROP_BUCKET,
    HPROP_LADLE,
    HPROP_TOWELS,
    HPROP_CAIRN,
    HPROP_FOOTPRINTS,
    HPROP_SIGN,
    HPROP_FLAG,
    HPROP_LANTERN,
    HPROP_SPOUT,
    HPROP_PIPE,
    HPROP_LEVER,
    HPROP_PINE,
    HPROP_BAMBOO,
    HPROP_BATHHOUSE,
    HPROP_CAVE,
    HPROP_BUN,
    HPROP_CHARM,
    HPROP_KIND_COUNT
} HotPropKind;

typedef struct HotProp {
    bool active;
    HotPropKind kind;
    float x;            /* the middle of its base (px) */
    float floor_y;      /* what it stands on (px); a coin or a charm: its middle */
    int variant;        /* a lever thrown, a second pine, ... */
} HotProp;

typedef struct HotPropField {
    HotProp items[MAX_HOT_PROPS];
} HotPropField;

void hot_props_clear(HotPropField *props);

/* One prop. False when full, `props` is NULL or `kind` is not a kind. */
bool hot_props_add(HotPropField *props, HotPropKind kind, float x, float floor_y, int variant);

#endif /* BERNIE_HOT_PROPS_H */
