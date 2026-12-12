/*
 * valve.c - The Elf Workshop's valve wheels and wall levers (see valve.h).
 */
#include "world/valve.h"

#include <string.h>

#include "core/config.h"

#define VALVE_AHEAD_COLS    3
#define VALVE_HEIGHT_PX     16.0f       /* the middle of the wheel above the floor: where his fist is */
#define VENTS_PER_VALVE     3

void valves_clear(ValveField *valves)
{
    memset(valves, 0, sizeof *valves);
}

bool valves_add(ValveField *valves, Vec2 pos, int group, bool lever)
{
    for (int i = 0; i < MAX_VALVES; i++) {
        if (!valves->items[i].active) {
            valves->items[i] = (Valve){ .active = true, .pos = pos, .group = group, .lever = lever };
            return true;
        }
    }
    return false;
}

int valves_place(ValveField *valves, SteamField *steams, const TileMap *map, int first_col, int last_col)
{
    valves_clear(valves);
    int made = 0;
    int in_group = 0;
    for (int i = 0; i < MAX_STEAMS; i++) {
        Steam *steam = &steams->items[i];
        const int col = (int)(steam->base.x / (float)TILE_SIZE);
        if (!steam->active || col < first_col || col > last_col) {
            continue;
        }
        if (in_group == 0) {
            const int at = col - VALVE_AHEAD_COLS;
            const bool open = at > first_col && tilemap_get(map, at, (int)(steam->base.y / (float)TILE_SIZE) - 1) == TILE_EMPTY;
            if (!open || !valves_add(valves, (Vec2){ ((float)at + 0.5f) * (float)TILE_SIZE, steam->base.y - VALVE_HEIGHT_PX }, made, made % 2 == 1)) {
                continue;               /* no room for a valve before this one: it stays unguarded */
            }
            made++;
        }
        steam->group = made - 1;
        in_group = (in_group + 1) % VENTS_PER_VALVE;
    }
    return made;
}

void valves_update(ValveField *valves)
{
    for (int i = 0; i < MAX_VALVES; i++) {
        Valve *valve = &valves->items[i];
        valve->events = 0;
        if (valve->active && valve->spin > 0.0f) {
            valve->spin -= TICK_DT;
        }
    }
}

Rect valve_rect(const Valve *valve)
{
    return (Rect){ valve->pos.x - VALVE_SIZE / 2.0f, valve->pos.y - VALVE_SIZE / 2.0f, VALVE_SIZE, VALVE_SIZE };
}

int valves_strike(ValveField *valves, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_VALVES; i++) {
        Valve *valve = &valves->items[i];
        if (valve->active && valve->spin <= 0.0f && rect_overlaps(valve_rect(valve), area)) {
            valve->spin = VALVE_SPIN_TIME;
            valve->events |= VALVE_EVENT_TURN;
            count++;
        }
    }
    return count;
}

int valves_count(const ValveField *valves)
{
    int count = 0;
    for (int i = 0; i < MAX_VALVES; i++) {
        count += valves->items[i].active ? 1 : 0;
    }
    return count;
}
