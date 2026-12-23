/*
 * hot_pools.[ch] - The Hot Springs' scalding pools (in the gaps between ledges) and fog banks (patches that hide what is ahead until the fan blows them away). Where they are; what they do is the
 * rules' when they come. No SDL.
 */
#ifndef BERNIE_HOT_POOLS_H
#define BERNIE_HOT_POOLS_H

#include <stdbool.h>

#include "core/geometry.h"
#include "core/tuning.h"

typedef struct HotPoolField {
    Rect pools[MAX_HOT_POOLS];          /* x, the water's surface y, width, depth; w 0: none */
    Rect fogs[MAX_HOT_FOGS];            /* a bank's box; w 0: none */
} HotPoolField;

void hot_pools_clear(HotPoolField *field);
bool hot_pools_add(HotPoolField *field, Rect water);
bool hot_fogs_add(HotPoolField *field, Rect bank);

#endif /* BERNIE_HOT_POOLS_H */
