/*
 * freeze.[ch] - Frozen enemies (see freeze.h).
 */
#include "npc/freeze.h"

#include <stddef.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"

bool freeze_start(float *frozen)
{
    if (*frozen > 0.0f && *frozen < FREEZE_HELD / 2.0f) {
        return false;
    }
    *frozen = FREEZE_SECONDS;
    return true;
}

bool freeze_iced(float frozen)
{
    return frozen > 0.0f && frozen < FREEZE_HELD / 2.0f;
}

bool freeze_tick(float *frozen, bool *thawed)
{
    if (thawed != NULL) {
        *thawed = false;
    }
    if (*frozen <= 0.0f) {
        return false;
    }
    *frozen -= TICK_DT;
    if (*frozen <= 0.0f) {
        *frozen = 0.0f;
        if (thawed != NULL) {
            *thawed = true;
        }
        return false;
    }
    return true;
}

float freeze_amount(float frozen)
{
    return clampf(frozen / FREEZE_SECONDS, 0.0f, 1.0f);
}
