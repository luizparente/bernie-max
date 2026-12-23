/*
 * clock_props.[ch] - See clock_props.h.
 */
#include "world/clock_props.h"

#include <stddef.h>
#include <string.h>

void clock_props_clear(ClockPropField *props)
{
    if (props != NULL) {
        memset(props, 0, sizeof *props);
    }
}

bool clock_props_add(ClockPropField *props, ClockPropKind kind, float x, float floor_y, int state)
{
    if (props == NULL || (int)kind < 0 || kind >= CPROP_KIND_COUNT) {
        return false;
    }
    for (int i = 0; i < MAX_CLOCK_PROPS; i++) {
        if (!props->items[i].active) {
            props->items[i] = (ClockProp){ true, kind, x, floor_y, state };
            return true;
        }
    }
    return false;
}
