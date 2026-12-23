/*
 * clocktower.h - Everything the Clocktower (stage 14) adds to a level, in one struct: where its parts stand (the layout), its creatures, its works, its switches and panels, the
 * Chrono Pocket Watch's pulse and the midnight ending. A Level builds one and the Game plays it; outside the tower it is all zeros and every rule over it does nothing. No SDL.
 */
#ifndef BERNIE_CLOCKTOWER_H
#define BERNIE_CLOCKTOWER_H

#include <stdbool.h>
#include <stdint.h>

#include "npc/cog_beetle.h"
#include "npc/cuckoo.h"
#include "npc/gargoyle.h"
#include "world/clock_machines.h"
#include "world/clock_panels.h"
#include "world/clock_props.h"
#include "world/clock_switches.h"

/* Where the tower's parts stand, in columns: the Clock Gate Foyer is what comes before the Gear Hall. */
typedef struct ClockLayout {
    int hall_first;             /* the Gear Hall begins... */
    int watch_col;              /* ...and ends with the watch on its hub */
    int shaft_first;            /* the Pendulum Shaft */
    int escapement_first;       /* the Escapement Room's stretch... */
    int room_first;             /* ...its chamber's first and last columns, between the brass panel and the far wall */
    int room_last;
    int bell_first;             /* the Bell Chamber */
    int bell_col;               /* the great bell */
} ClockLayout;

/* What happened to the tower as a whole in the last tick (bits). */
enum {
    CLOCK_EVENT_PULSE = 1,      /* the watch has opened: a pulse */
    CLOCK_EVENT_PULSE_WIDE = 2, /* ...a charged one */
    CLOCK_EVENT_TIME_RUNS = 4,   /* time runs true again */
    CLOCK_EVENT_TOLL = 8,       /* a stroke of midnight */
    CLOCK_EVENT_SNAP = 16,      /* the jammed gear has snapped free */
    CLOCK_EVENT_CLANK = 64      /* the works have caught him */
};

typedef struct Clocktower {
    bool present;
    bool hung;                      /* a laid tower: its planks, lifts, hands and pendulums are shown hanging from (or standing on) something */
    ClockLayout layout;
    CogBeetleField beetles;         /* the Cog Beetles (cog_beetle.h) */
    CuckooField cuckoos;            /* the Cuckoo Sentries (cuckoo.h) */
    GargoyleField gargoyles;        /* the Chime Gargoyles (gargoyle.h) */
    ClockMachineField machines;     /* gears, pendulums, platforms, hands, pawls, weights, drums (clock_machines.h) */
    ClockPropField props;           /* the still things (clock_props.h) */
    ClockSwitchField switches;      /* lever boxes and winding keys (clock_switches.h) */
    ClockPanelField panels;         /* the Escapement Room's brass panels (clock_panels.h) */
    float pulse;                    /* seconds since the last pulse (0: none yet): its ring is drawn while young */
    Vec2 pulse_at;
    bool pulse_wide;
    float stop_left;                /* seconds more that time stands still inside the ring */
    float finale;                   /* seconds since he reached the bell (0: not yet) */
    int tolls;                      /* strokes struck */
    uint8_t events;
} Clocktower;

#endif /* BERNIE_CLOCKTOWER_H */
