/*
 * hot_pools.c - See hot_pools.h.
 */
#include "world/hot_pools.h"

#include <stddef.h>
#include <string.h>

void hot_pools_clear(HotPoolField *field)
{
    if (field != NULL) {
        memset(field, 0, sizeof *field);
    }
}

static bool add(Rect *slots, int count, Rect rect)
{
    if (rect.w <= 0.0f || rect.h <= 0.0f) {
        return false;
    }
    for (int i = 0; i < count; i++) {
        if (slots[i].w <= 0.0f) {
            slots[i] = rect;
            return true;
        }
    }
    return false;
}

bool hot_pools_add(HotPoolField *field, Rect water)
{
    return field != NULL && add(field->pools, MAX_HOT_POOLS, water);
}

bool hot_fogs_add(HotPoolField *field, Rect bank)
{
    return field != NULL && add(field->fogs, MAX_HOT_FOGS, bank);
}
