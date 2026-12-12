/*
 * valve.[ch] - The Elf Workshop's valve wheels and wall levers.
 *
 * A valve is a wheel (or a lever) on a pipe stub in the wall at the height of his fist, a few tiles before a cluster of steam vents. Only the Clockwork Yo-Yo can turn it from
 * where he stands (a yo-yo strike, `valves_strike`): it spins for VALVE_SPIN_TIME and every vent of its group is shut for VALVE_SHUT_TIME (steam.h, game_valves.h). A blow of any
 * other kind does nothing to it. No SDL.
 */
#ifndef BERNIE_VALVE_H
#define BERNIE_VALVE_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/steam.h"
#include "world/tilemap.h"

#define VALVE_SPIN_TIME 1.2f

typedef struct Valve {
    bool active;
    Vec2 pos;           /* the middle of the wheel */
    int group;          /* the vents it shuts (steam.group) */
    bool lever;         /* a lever rather than a wheel: the same, to look at */
    float spin;         /* seconds of spinning left */
    uint8_t events;
} Valve;

enum {
    VALVE_EVENT_TURN = 1        /* it has just been turned */
};

typedef struct ValveField {
    Valve items[MAX_VALVES];
} ValveField;

void valves_clear(ValveField *valves);

/* Puts a valve with its middle at `pos` that shuts the vents of `group`. False when full. */
bool valves_add(ValveField *valves, Vec2 pos, int group, bool lever);

/*
 * Gives the vents of `steams` that stand in columns `first_col`..`last_col` to valves, three vents to each (the next ones in the row), and puts each valve VALVE_AHEAD_COLS
 * before its first vent, at the height of his fist, on the open floor. Returns how many valves.
 */
int valves_place(ValveField *valves, SteamField *steams, const TileMap *map, int first_col, int last_col);

void valves_update(ValveField *valves);

Rect valve_rect(const Valve *valve);

/* Turns every valve whose box overlaps `area`; how many (a valve already spinning is not turned again). */
int valves_strike(ValveField *valves, Rect area);

int valves_count(const ValveField *valves);

#endif /* BERNIE_VALVE_H */
