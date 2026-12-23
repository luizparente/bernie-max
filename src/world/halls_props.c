/*
 * halls_props.c - The furniture of the Snow Queen's Halls (see halls_props.h).
 */
#include "world/halls_props.h"

#include <stddef.h>
#include <string.h>

void halls_props_clear(HallsPropField *field)
{
    if (field != NULL) {
        memset(field, 0, sizeof *field);
    }
}

HallsProp *halls_props_add(HallsPropField *field, HallsPropKind kind, float x, float y)
{
    static const Vec2 k_size[QPROP_KIND_COUNT] = {
        [QPROP_MIRROR] = { 64.0f, 96.0f },        [QPROP_MIRROR_DOOR] = { 64.0f, 96.0f },   [QPROP_MIRROR_LEDGE] = { 64.0f, 96.0f },
        [QPROP_SLIDING_PANEL] = { 40.0f, 80.0f }, [QPROP_WARP_FRAME] = { 34.0f, 46.0f },    [QPROP_THRONE_DOORS] = { 80.0f, 104.0f },
        [QPROP_CHANDELIER] = { 56.0f, 56.0f },    [QPROP_ICICLES] = { 32.0f, 40.0f },       [QPROP_PLATFORM] = { 40.0f, 14.0f },
        [QPROP_LIFT] = { 40.0f, 10.0f },          [QPROP_BRIDGE] = { 64.0f, 8.0f },        [QPROP_BALUSTRADE] = { 48.0f, 48.0f },
    };
    if (field == NULL || (int)kind < 0 || kind >= QPROP_KIND_COUNT) {
        return NULL;
    }
    for (int i = 0; i < MAX_HALLS_PROPS; i++) {
        HallsProp *p = &field->items[i];
        if (!p->active) {
            *p = (HallsProp){ .active = true, .kind = kind, .x = x, .y = y, .w = k_size[kind].x, .h = k_size[kind].y };
            return p;
        }
    }
    return NULL;
}
