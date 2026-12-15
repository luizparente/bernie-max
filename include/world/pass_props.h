/*
 * pass_props.[ch] - What is scattered over Blizzard Pass: the ground detail that makes it an eerie place and the scenery that marks the way.
 *
 * Every prop is a picture standing on the snow (nothing solid: he walks in front of it): the bones (skulls, ribcages, femurs, spines), rusted swords and broken shields stuck in
 * the drifts, footprints and the drag marks that lead to a heap of bones (a heap that is only scenery: the Bone Wanderers' own heaps are in npc/wanderer.h), broken sleds,
 * dead trees hung with bones, rags and banners, and, in the graveyard, headstones and leaning grave markers. The ones that mark the way are LANTERN POSTS (a small warm
 * light) and WIND-SHELTER ROCKS (and the headstones and ice walls: the calm pockets, `wind_add_shelter`). Placed from streams of their own, so none moves another. No SDL.
 */
#ifndef BERNIE_PASS_PROPS_H
#define BERNIE_PASS_PROPS_H

#include <stdbool.h>
#include <stdint.h>

#include "core/tuning.h"
#include "world/tilemap.h"
#include "world/wind.h"

typedef enum PassPropKind {
    PROP_SKULL,
    PROP_RIBCAGE,
    PROP_FEMURS,
    PROP_SPINE,
    PROP_SWORD,             /* a rusted sword stuck in a drift */
    PROP_SHIELD,            /* a broken shield */
    PROP_FOOTPRINTS,
    PROP_DRAG,              /* drag marks leading to a bone pile */
    PROP_BONE_PILE,         /* a heap of bones (scenery only) */
    PROP_WRECK,             /* broken-sled wreckage */
    PROP_DEAD_TREE,         /* with bones tangled in its branches */
    PROP_BANNER,            /* a tattered banner on a pole: in front of him */
    PROP_SHELTER_ROCK,      /* a rock that breaks the wind: the calm pocket behind it */
    PROP_LANTERN_POST,
    PROP_HEADSTONE,         /* the graveyard's: a calm pocket too */
    PROP_GRAVE_MARKER,      /* a leaning wooden marker */
    PROP_KIND_COUNT
} PassPropKind;

typedef struct PassProp {
    bool active;
    PassPropKind kind;
    float x;                /* its middle */
    float y;                /* the snow it stands on (px) */
    int variant;            /* which of PASS_PROP_VARIANTS */
} PassProp;

#define PASS_PROP_VARIANTS 3

typedef struct PassPropField {
    PassProp items[MAX_PASS_PROPS];
    int count;
} PassPropField;

void pass_props_clear(PassPropField *props);

/* Adds one. False when full. */
bool pass_props_add(PassPropField *props, PassPropKind kind, float x, float y, int variant);

/*
 * Scatters `kind` along columns `first_col`..`last_col`, `gap_min`..`gap_max` columns apart, each on the firm ground at its column (a stream of its own from `seed`
 * and `kind`). A rock, a headstone and a lantern post stand only where the floor is flat for three columns. Returns how many. When `wind` is not NULL a shelter rock or a headstone
 * also makes a calm pocket (WIND_SHELTER_LEE_COLS to its lee, the left, and the width of the rock).
 */
int pass_props_scatter(PassPropField *props, const TileMap *map, uint32_t seed, PassPropKind kind, int first_col, int last_col, int gap_min, int gap_max, Wind *wind);

int pass_props_count(const PassPropField *props, PassPropKind kind);

#endif /* BERNIE_PASS_PROPS_H */
