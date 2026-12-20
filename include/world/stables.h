/*
 * stables.h - Everything Reindeer Stables (stage 11) adds to a level, in one struct: where its parts stand and, as they are built, the fields of its creatures, hazards and scenery.
 * A Level builds one and the Game plays it; outside the stables it is all zeros and every rule over it does nothing.
 */
#ifndef BERNIE_STABLES_H
#define BERNIE_STABLES_H

#include <stdbool.h>

#include "npc/brute.h"
#include "npc/crow.h"
#include "npc/scarecrow.h"
#include "world/ring.h"

/* Where the stables' parts stand, in columns (all 0 outside the stables). */
typedef struct StablesLayout {
    int hall_first;         /* the Main Stall Hall begins (the Stable Yard is what comes before)... */
    int loft_first;         /* ...the Hayloft Climb: the first column of the stretch with a loft deck over it... */
    int loft_last;          /* ...and its last... */
    int paddock_first;      /* ...the Paddock Run, in the open air... */
    int exit_first;         /* ...and the last run to the paddock gates and the pole */
    int reins_col;          /* the column of the peg where the Golden Reins hang, at the far end of the loft deck (0 when there is none) */
} StablesLayout;

typedef struct Stables {
    StablesLayout layout;
    ScarecrowField scarecrows;  /* the Straw Scarecrows (scarecrow.h) */
    CrowField crows;            /* the Horseshoe Crows (crow.h) */
    BruteField brutes;          /* the Stable Hand Brutes (brute.h) */
    RingField rings;            /* the paddock's iron rings, and the swing on one (ring.h) */
    bool present;           /* this level is the stables: the rules run */
} Stables;

#endif /* BERNIE_STABLES_H */
