/*
 * wreck.h - Everything the Icebound Wreck (stage 9) adds to a level, in one struct: where its parts stand and the fields of its list, barrels, creatures, and scenery.
 * A Level builds one and the Game plays it; outside the wreck it is all zeros and every rule over it does nothing.
 */
#ifndef BERNIE_WRECK_H
#define BERNIE_WRECK_H

#include <stdbool.h>

#include "npc/cannoneer.h"
#include "npc/parrot.h"
#include "npc/scuttler.h"
#include "world/barrel.h"
#include "world/icicle.h"
#include "world/listing.h"
#include "world/wreck_props.h"

/* A gap in the floor the generator left (a water gap of the bay, a floe field, a hatch in a deck): where, and how wide. */
typedef struct WreckGap {
    int first_col;
    int cols;
    int surface_row;        /* the row of the floor either side of it */
    bool floes;             /* a wide gap with floes, plates or barrels across it (not a plain jump) */
    bool hatch;             /* a hatch: it opens onto a plate below, not onto water */
} WreckGap;

/* Where the wreck's parts stand, in columns (all 0 outside the wreck). */
typedef struct WreckLayout {
    int gangway_first;      /* the gangway's first step (the Frozen Bay is what comes before)... */
    int deck_first;         /* ...the Listing Deck's first column (the gangway ends)... */
    int wheel_col;          /* ...the ship's wheel, where the bow stands, at the end of the deck... */
    int hold_first;         /* ...the Rigging: the Flooded Hold under its deck (the lid) from here... */
    int hold_last;          /* ...to here... */
    int stern_first;        /* ...the Captain's Stern... */
    int exit_first;         /* ...and the last run to the pole */
    int hold_spans;         /* how many stretches of the lid there are between its hatches (the hold's crawl spaces): each has its first column... */
    int span_first[MAX_WRECK_SPANS];
    int span_cols[MAX_WRECK_SPANS];     /* ...and its width */
    WreckGap gaps[MAX_WRECK_GAPS];
    int gap_count;
} WreckLayout;

typedef struct Wreck {
    WreckLayout layout;
    Listing listing;            /* the list: the push to the left on the ship's decks (listing.h) */
    BarrelField barrels;        /* the casks, cannonballs and crates that roll down it (barrel.h) */
    ScuttlerField scuttlers;    /* the Barnacle Scuttlers (scuttler.h) */
    ParrotField parrots;        /* the Spectral Parrots (parrot.h) */
    CannoneerField cannoneers;  /* the Frozen Cannoneers and their cannonballs (cannoneer.h) */
    IcicleField icicles;        /* the stalactites under the yardarms and the rails (icicle.h) */
    WreckPropField props;       /* the scenery (wreck_props.h) */
    bool present;               /* this level is a wreck: the rules run */
} Wreck;

#endif /* BERNIE_WRECK_H */
