/*
 * fort.h - Everything the Snow Fort (the user's "Level: Snow Fort" brief, 2026-12-20) adds to a level, in one struct: where its parts stand and the fields of its creatures, machines and scenery.
 * A Level builds one and the Game plays it; outside the fort it is all zeros and every rule over it does nothing.
 */
#ifndef BERNIE_FORT_H
#define BERNIE_FORT_H

#include <stdbool.h>

#include "core/tuning.h"
#include "npc/ice_knight.h"
#include "world/catapult.h"
#include "world/drawbridge.h"
#include "world/fort_props.h"
#include "world/icicle.h"
#include "world/portcullis.h"
#include "npc/kite_scout.h"
#include "npc/snowling.h"

/* What fills a gap in the floor the generator left. */
typedef enum FortGapKind {
    FORT_GAP_PIT,           /* a plain gap he jumps */
    FORT_GAP_FLOES,         /* a wide moat crossed on ice floes */
    FORT_GAP_LEDGES,        /* ...or on crumbling snow-brick ledges (they fall FORT_CRUMBLE_SECONDS after the first step) */
    FORT_GAP_BRIDGE,        /* ...or over a frozen drawbridge that a lever box lowers */
    FORT_GAP_SLIDER,        /* ...or on a sliding ice block that rides a rail across it */
    FORT_GAP_HATCH          /* a hatch in the maze's lid onto the dungeon */
} FortGapKind;

typedef struct FortGap {
    int first_col;
    int cols;
    int surface_row;        /* the row of the floor either side of it */
    FortGapKind kind;
} FortGap;

/* Where the fort's parts stand, in columns (all 0 outside the fort). */
typedef struct FortLayout {
    int courtyard_first;    /* the Gatehouse Courtyard begins... */
    int shield_col;         /* ...the Holly Shield on its rack at the far end of it... */
    int stair_first;        /* ...the stair up into the Ice Maze... */
    int maze_first;         /* ...the maze's roof and lid begin... */
    int maze_last;          /* ...and end... */
    int battlement_first;   /* ...the Battlement Run... */
    int keep_first;         /* ...the Keep Ascent (the stair down into the inner ward)... */
    int keep_tier_first[FORT_KEEP_TIERS];   /* ...the first column of each tier's wall... */
    int exit_first;         /* ...and the last run to the pole on the roof */
    int maze_spans;         /* how many stretches of the lid there are between its hatches (the dungeon's cells): each has its first column... */
    int span_first[MAX_FORT_SPANS];
    int span_cols[MAX_FORT_SPANS];          /* ...and its width */
    FortGap gaps[MAX_FORT_GAPS];
    int gap_count;
} FortLayout;

typedef struct Fort {
    FortLayout layout;
    bool present;               /* this level is the fort: the rules run */
    int barney_cell;            /* which of the villagers is Barney, in a game that has not found him yet (carry.h) */
    SnowlingField snowlings;    /* the Bucket-Helm Snowlings (snowling.h) */
    KiteScoutField kites;       /* the Kite Scouts and their bombs (kite_scout.h) */
    IceKnightField knights;     /* the Ice Knights (ice_knight.h) */
    IcicleField icicles;        /* the icicle clusters that hang under the maze's roof (icicle.h) */
    DrawbridgeField bridges;    /* the drawbridges over the moats and their lever boxes (drawbridge.h) */
    PortcullisField gates;      /* the portcullises across the maze (portcullis.h) */
    CatapultField catapults;    /* the catapult terraces (catapult.h) */
    FortPropField props;        /* the scenery: ground detail, wall hangings, torches (fort_props.h) */
} Fort;

#endif /* BERNIE_FORT_H */
