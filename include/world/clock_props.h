/*
 * clock_props.[ch] - The clock tower's still things: the floor clutter (cogs, springs, screws, tools), the machines he will work (lever boxes, winding keys, mail tubes), the panel that
 * hides the escapement room, and the great bell. Each stands with the middle of its base at (x, floor_y). Scenery only. No SDL.
 */
#ifndef BERNIE_CLOCK_PROPS_H
#define BERNIE_CLOCK_PROPS_H

#include <stdbool.h>

#include "core/tuning.h"

typedef enum ClockPropKind {
    CPROP_COGS,
    CPROP_SPRING,
    CPROP_SCREWS,
    CPROP_SPROCKET,
    CPROP_OILCAN,
    CPROP_WRENCH,
    CPROP_HAMMER,
    CPROP_SPARE_HAND,       /* a clock hand off its arbor, leaning on the wall */
    CPROP_VALVE,            /* a steam valve with the Baron's warning nailed over it */
    CPROP_LEVER,            /* a lever box; `state` 0 off, 1 on */
    CPROP_WINDKEY,          /* a winding key; turns */
    CPROP_TUBE,             /* a pneumatic mail tube's mouth */
    CPROP_PANEL,            /* the brass panel before the escapement room */
    CPROP_BELL,             /* the great bell in its frame; `state` 1: swinging */
    CPROP_COIN,             /* a cog coin */
    CPROP_KIND_COUNT
} ClockPropKind;

typedef struct ClockProp {
    bool active;
    ClockPropKind kind;
    float x, floor_y;
    int state;
} ClockProp;

typedef struct ClockPropField {
    ClockProp items[MAX_CLOCK_PROPS];
} ClockPropField;

void clock_props_clear(ClockPropField *props);

/* One prop. False when full or `kind` is not a kind. */
bool clock_props_add(ClockPropField *props, ClockPropKind kind, float x, float floor_y, int state);

#endif /* BERNIE_CLOCK_PROPS_H */
