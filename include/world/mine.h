/*
 * mine.h - Everything Abandoned Mine (stage 8) adds to a level, in one struct: where its parts stand and the fields of its light, machines, creatures and scenery.
 * A Level builds one and the Game plays it; outside the mine it is all zeros and every rule over it does nothing.
 */
#ifndef BERNIE_MINE_H
#define BERNIE_MINE_H

#include <stdbool.h>

#include "npc/gremlin.h"
#include "npc/golem.h"
#include "npc/swooper.h"
#include "world/mine_lamp.h"
#include "world/rockfall.h"

/* Where the mine's parts stand, in columns (all 0 outside a mine). */
typedef struct MineLayout {
    int rail_first;             /* the Rail Run: the flat where the cart waits (Timber Tunnels are what comes before)... */
    int rail_last;              /* ...to the last column of the torch's bay */
    int bay_first;              /* the bay's first column: the cart stops here */
    int torch_col;              /* where the Miner's Torch hangs */
    int gilded_first;           /* the Gilded Cavern: its ramp up begins... */
    int gilded_last;            /* ...and its ramp down ends */
    int gallery_first;          /* the Flooded Gallery under its raised floor (columns of the cavity)... */
    int gallery_last;
    int shaft_first;            /* the Deep Shaft: the bank where the climb starts... */
    int shaft_last;             /* ...and the last column of its pit */
    int exit_first;             /* the surface bank, the cage and the pole */
} MineLayout;

typedef struct Mine {
    MineLayout layout;
    MineLampField lamps;        /* the rare lanterns and hanging lamps (mine_lamp.h) */
    GremlinField gremlins;      /* the Coal Gremlins on the floors and rails */
    SwooperField swoopers;      /* the Gravebat Swoopers hanging from the roof */
    GolemField golems;          /* the Stone Golems */
    RockfallField rockfall;     /* stalactites, cave-ins and boulders (rockfall.h) */
    float light_radius;         /* how far he sees now: grows to the torch's once it is found (mine_light.h) */
    bool torch_found;           /* he has pulled the Miner's Torch from its bracket: the light stays larger for the rest of the stage */
    bool present;               /* this level is a mine: the rules run */
} Mine;

#endif /* BERNIE_MINE_H */
