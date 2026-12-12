/*
 * workshop.h - Everything the Elf Workshop (stage 6) adds to a level, in one struct: where its parts stand (the layout) and the fields of its machines and creatures.
 * A Level builds one and the Game plays it; outside the workshop it is all zeros and every rule over it does nothing.
 */
#ifndef BERNIE_WORKSHOP_H
#define BERNIE_WORKSHOP_H

#include "npc/chugger.h"
#include "npc/jumper.h"
#include "npc/trundler.h"
#include "world/attic.h"
#include "world/belt.h"
#include "world/cog.h"
#include "world/mover.h"
#include "world/press.h"
#include "world/roller.h"
#include "world/steam.h"
#include "world/tinsel.h"
#include "world/valve.h"
#include "world/warp.h"

/* Where the workshop's parts stand, in columns (all 0 outside a workshop): what the renderer, the music and the creatures read. */
typedef struct WorkshopLayout {
    int alley_first;            /* Assembly Line Alley begins (the Loading Dock is what comes before)... */
    int loft_first;             /* ...the Pipe Loft... */
    int hall_first;             /* ...the Paint and Packing Hall's flat floor (the gallery hangs over it)... */
    int hall_last;
    int boiler_first;           /* ...the Boiler Hall Gantry... */
    int exit_first;             /* ...and the final belt out */
} WorkshopLayout;

typedef struct Workshop {
    WorkshopLayout layout;
    BeltField belts;            /* the conveyor belts (belt.h) */
    MoverField movers;    /* catwalks, lifts and pistons: the moving platforms (mover.h) */
    SteamField steams;          /* the steam vents (steam.h) */
    PressField presses;         /* the stamping presses (press.h) */
    ValveField valves;          /* the valve wheels and levers that shut the vents (valve.h) */
    RollerField rollers;        /* the rolling toys and their chutes (roller.h) */
    TrundlerField trundlers;    /* the Tin Soldier Trundlers (trundler.h) */
    JumperField jumpers;        /* the Jack-in-the-Box Jumpers (jumper.h) */
    ChuggerField chuggers;      /* the Choo-Choo Chuggers (chugger.h) */
    WarpField warps;            /* the toy-chute warps (warp.h), the loft's secret one among them */
    CogField cogs;              /* the gears bolted to the walls (cog.h) */
    TinselField tinsels;        /* the tangled tinsel hanging from the roof (tinsel.h) */
    Attic attic;                /* the hidden loft over the gallery (attic.h) */
    bool riding;                /* he was standing on a moving platform at the end of the last tick (so that stepping off it onto a shelf is forgiven) */
    float rider_bottom;         /* where the bottom of his body stood at the end of the last tick (the moving platforms land him from it) */
} Workshop;

#endif /* BERNIE_WORKSHOP_H */
