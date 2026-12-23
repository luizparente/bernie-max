/*
 * clock_switches.[ch] - The tower's lever boxes and winding keys. Any blow works them: a lever stops the gear train it is geared to, or starts it again; a winding key winds a
 * platform that stands still and sets it in motion for good. No SDL.
 */
#ifndef BERNIE_CLOCK_SWITCHES_H
#define BERNIE_CLOCK_SWITCHES_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/clock_machines.h"
#include "world/clock_props.h"

enum {
    CSWITCH_EVENT_LEVER = 1,        /* a lever has just been thrown */
    CSWITCH_EVENT_WIND = 2          /* a key has just been wound */
};

typedef struct ClockSwitch {
    bool active;
    bool winds;             /* a winding key, not a lever */
    Vec2 base;              /* the middle of its foot (px) */
    int train;              /* the machines that answer to it */
    int prop;               /* its picture among the props */
    bool on;                /* thrown, or wound */
    float cooldown;
    uint8_t events;
} ClockSwitch;

typedef struct ClockSwitchField {
    ClockSwitch items[MAX_CLOCK_SWITCHES];
} ClockSwitchField;

void clock_switches_clear(ClockSwitchField *switches);

/* Stands a lever (or a key) with its foot at `base`, with its picture in `props`; the machines of `train` answer it. False when either field is full. */
bool clock_switches_add(ClockSwitchField *switches, ClockPropField *props, Vec2 base, int train, bool winds);

Rect clock_switch_rect(const ClockSwitch *which);

/* One tick: events are cleared and the cooldowns run. */
void clock_switches_update(ClockSwitchField *switches);

/* A blow over `area`: every switch in it that is ready answers. How many. */
int clock_switches_strike(ClockSwitchField *switches, ClockMachineField *machines, ClockPropField *props, Rect area);

#endif /* BERNIE_CLOCK_SWITCHES_H */
