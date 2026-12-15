/*
 * pass.h - Everything Blizzard Pass (stage 7) adds to a level, in one struct: where its parts stand and the fields of its wind, snowballs, creatures and scenery.
 * A Level builds one and the Game plays it; outside the pass it is all zeros and every rule over it does nothing.
 */
#ifndef BERNIE_PASS_H
#define BERNIE_PASS_H

#include "npc/archer.h"
#include "npc/swordsman.h"
#include "npc/wanderer.h"
#include "world/avalanche.h"
#include "world/drift.h"
#include "world/icicle.h"
#include "world/pass_props.h"
#include "world/warp.h"
#include "world/wind.h"

/* Where the pass's parts stand, in columns (all 0 outside the pass). */
typedef struct PassLayout {
    int ravine_first;           /* Bone Ravine begins (the Moonlit Approach is what comes before)... */
    int slope_first;            /* ...the Avalanche Slope (down to the valley and up again)... */
    int slope_last;
    int graveyard_first;        /* ...the Frozen Graveyard's flat floor (the optional route runs over it)... */
    int graveyard_last;
    int summit_first;           /* ...the Summit Ridge... */
    int exit_first;             /* ...and the last run to the pole */
    int staff_col;              /* where the Winter Staff stands */
    int crevasse_first[MAX_PASS_CREVASSES];     /* every crevasse: its first column... */
    int crevasse_cols[MAX_PASS_CREVASSES];      /* ...and how wide it is */
    int crevasse_count;
} PassLayout;

typedef struct Pass {
    PassLayout layout;
    Wind wind;                  /* the headwind and its gusts, the calm pockets (wind.h) */
    AvalancheField avalanche;   /* the giant snowballs and the sleds (avalanche.h) */
    IcicleField icicles;        /* under the overhangs (icicle.h) */
    DriftField drifts;          /* deep snow (drift.h) */
    PassPropField props;        /* the scenery (pass_props.h) */
    WandererField wanderers;    /* the Bone Wanderers (wanderer.h) */
    SwordsmanField swordsmen;   /* the Bone Swordsmen (swordsman.h) */
    ArcherField archers;        /* the Bone Archers and their arrows (archer.h) */
    bool present;               /* this level is a pass: the rules run */
} Pass;

#endif /* BERNIE_PASS_H */
