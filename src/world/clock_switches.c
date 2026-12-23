/*
 * clock_switches.c - See clock_switches.h.
 */
#include "world/clock_switches.h"

#include <stddef.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"

#define SWITCH_W 22.0f
#define SWITCH_H 26.0f

void clock_switches_clear(ClockSwitchField *switches)
{
    if (switches != NULL) {
        memset(switches, 0, sizeof *switches);
    }
}

bool clock_switches_add(ClockSwitchField *switches, ClockPropField *props, Vec2 base, int train, bool winds)
{
    if (switches == NULL || props == NULL) {
        return false;
    }
    for (int i = 0; i < MAX_CLOCK_SWITCHES; i++) {
        if (switches->items[i].active) {
            continue;
        }
        for (int p = 0; p < MAX_CLOCK_PROPS; p++) {
            if (!props->items[p].active) {
                (void)clock_props_add(props, winds ? CPROP_WINDKEY : CPROP_LEVER, base.x, base.y, 0);
                switches->items[i] = (ClockSwitch){ .active = true, .winds = winds, .base = base, .train = train, .prop = p };
                return true;
            }
        }
        return false;
    }
    return false;
}

Rect clock_switch_rect(const ClockSwitch *which)
{
    return (Rect){ which->base.x - SWITCH_W / 2.0f, which->base.y - SWITCH_H, SWITCH_W, SWITCH_H };
}

void clock_switches_update(ClockSwitchField *switches)
{
    for (int i = 0; i < MAX_CLOCK_SWITCHES; i++) {
        ClockSwitch *which = &switches->items[i];
        which->events = 0;
        which->cooldown = maxf(which->cooldown - TICK_DT, 0.0f);
    }
}

int clock_switches_strike(ClockSwitchField *switches, ClockMachineField *machines, ClockPropField *props, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_CLOCK_SWITCHES; i++) {
        ClockSwitch *which = &switches->items[i];
        if (!which->active || which->cooldown > 0.0f || (which->winds && which->on) || !rect_overlaps(clock_switch_rect(which), area)) {
            continue;
        }
        which->on = !which->on;
        which->cooldown = CLOCK_SWITCH_COOLDOWN;
        which->events |= which->winds ? CSWITCH_EVENT_WIND : CSWITCH_EVENT_LEVER;
        props->items[which->prop].state = which->on ? 1 : 0;
        for (int m = 0; m < MAX_CLOCK_MACHINES; m++) {
            ClockMachine *machine = &machines->items[m];
            if (machine->active && machine->train == which->train) {
                machine->halted = which->winds ? false : !machine->halted;
            }
        }
        count++;
    }
    return count;
}
