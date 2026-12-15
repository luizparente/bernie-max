/*
 * skeleton_fall.[ch] - How a struck skeleton falls to pieces and gets up again (see skeleton_fall.h).
 */
#include "npc/skeleton_fall.h"

#include "core/config.h"
#include "core/tuning.h"

#define ASSEMBLE_FROM (SKELETON_REVIVE_TIME - SKELETON_REASSEMBLE_TIME)

bool skeleton_fall_assembling_begins(float timer)
{
    return timer - TICK_DT < ASSEMBLE_FROM && timer >= ASSEMBLE_FROM;
}

bool skeleton_fall_done(float timer)
{
    return timer >= SKELETON_REVIVE_TIME;
}
