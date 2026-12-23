/*
 * hot_props.c - See hot_props.h.
 */
#include "world/hot_props.h"

#include <stddef.h>
#include <string.h>

void hot_props_clear(HotPropField *props)
{
    if (props != NULL) {
        memset(props, 0, sizeof *props);
    }
}

bool hot_props_add(HotPropField *props, HotPropKind kind, float x, float floor_y, int variant)
{
    if (props == NULL || (int)kind < 0 || kind >= HPROP_KIND_COUNT) {
        return false;
    }
    for (int i = 0; i < MAX_HOT_PROPS; i++) {
        HotProp *prop = &props->items[i];
        if (!prop->active) {
            *prop = (HotProp){ true, kind, x, floor_y, variant };
            return true;
        }
    }
    return false;
}
