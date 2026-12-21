/*
 * falls_props.[ch] - The Fishing Camp's furniture: huts, drying racks, crates, barrels and lamp posts standing ON the floor of the camp (the user, 2026-12-20, about the old backdrop hut: "a floating container... must be
 * substantially improved, and NOT look like it's floating"). Scenery only: nothing here is solid or hurts. Each stands on a stretch of firm, flat floor as wide as itself (so its base is always on the ground and never in
 * the air or in a wall), spaced out along the camp from a stream of its own, and never beside the harpoon's sled. No SDL.
 */
#ifndef BERNIE_FALLS_PROPS_H
#define BERNIE_FALLS_PROPS_H

#include <stdbool.h>
#include <stdint.h>

#include "core/tuning.h"
#include "world/tilemap.h"

typedef enum FallsPropKind {
    FPROP_HUT,          /* a fishing hut: plank walls, a snowy roof, a door, a lit window, a chimney with smoke */
    FPROP_RACK,         /* a drying rack: two posts, a rail, a row of fish */
    FPROP_CRATES,       /* three crates stacked */
    FPROP_BARREL,       /* a barrel with iron hoops */
    FPROP_LAMP,         /* a lamp post with a warm lantern */
    FPROP_KIND_COUNT
} FallsPropKind;

typedef struct FallsProp {
    bool active;
    FallsPropKind kind;
    float x;            /* the middle of its base (px) */
    float floor_y;      /* the floor it stands on (px) */
} FallsProp;

typedef struct FallsPropField {
    FallsProp items[MAX_FALLS_PROPS];
} FallsPropField;

void falls_props_clear(FallsPropField *props);

/* One prop. False when full or `kind` is not a kind. */
bool falls_props_add(FallsPropField *props, FallsPropKind kind, float x, float floor_y);

/* How many columns of flat floor a prop needs under it. */
int falls_prop_cols(FallsPropKind kind);

/* Along columns `first_col`..`last_col`, FALLS_PROP_GAP_MIN_COLS..MAX apart, each on flat floor as wide as itself, none within `avoid_cols` of column `avoid_col` (the sled); a hut first, then the rest in turn. How many. */
int falls_props_place(FallsPropField *props, const TileMap *map, uint32_t seed, int first_col, int last_col, int avoid_col, int avoid_cols);

int falls_props_count(const FallsPropField *props);

#endif /* BERNIE_FALLS_PROPS_H */
