/*
 * falls.h - Everything Arctic Falls (the user's brief of 2026-12-20) adds to a level, in one struct: where its parts stand, and (as the stage is built) the fields of its geysers, floes, creatures and scenery.
 * A Level builds one and the Game plays it; outside Arctic Falls it is all zeros and every rule over it does nothing.
 */
#ifndef BERNIE_FALLS_H
#define BERNIE_FALLS_H

#include <stdbool.h>

#include "core/tuning.h"
#include "npc/piranha.h"
#include "npc/trooper.h"
#include "npc/walrus.h"
#include "world/falls_gap.h"
#include "world/falls_props.h"
#include "world/geyser.h"
#include "world/icicle.h"

/* Where the parts of the stage stand, in columns (all 0 outside Arctic Falls). */
typedef struct FallsLayout {
    int camp_first;         /* the Fishing Camp begins (the Ice Shelf Approach is what comes before)... */
    int climb_first;        /* ...the Cascade Climb: the foot of the first wall... */
    int wall_col[2];        /* ...the columns of its two walls (the first is the one with the Falls Cave behind it)... */
    int top_first;          /* ...the top of the falls, where the floor drops back down... */
    int cave_door_col;      /* ...the cracked wall that closes the Falls Cave (only the charged harpoon opens it)... */
    int cave_first;         /* ...the cave's first and last column (0 when none)... */
    int cave_last;
    int rapids_first;       /* ...the Rapids Crossing... */
    int exit_first;         /* ...and the last run to the pole */
    FallsGap gaps[MAX_FALLS_GAPS];
    int gap_count;
} FallsLayout;

typedef struct Falls {
    FallsLayout layout;
    TrooperField troopers;  /* the creatures... */
    PiranhaField piranhas;
    WalrusField walruses;
    GeyserField geysers;    /* ...the hazards: freezing geysers, ice chunks that fall on a rhythm */
    IcicleField icicles;
    FallsPropField props;   /* the camp's furniture, standing on its floor (scenery) */
    bool present;           /* this level is Arctic Falls: the rules run */
} Falls;

#endif /* BERNIE_FALLS_H */
