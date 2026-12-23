/*
 * sleigh_team.[ch] - See sleigh_team.h.
 */
#include "world/sleigh_team.h"

#include "core/mathutil.h"
#include "core/tuning.h"

int sleigh_team_step(int view_w)
{
    const int room = view_w - SLEIGH_STOP_MIN - SLEIGH_TEAM_FIRST - SLEIGH_TEAM_AHEAD - SLEIGH_TEAM_NOSE - SLEIGH_TEAM_EDGE;
    return clampi(room / SLEIGH_TEAM_PAIRS, SLEIGH_TEAM_STEP_MIN, SLEIGH_TEAM_STEP_MAX);
}

int sleigh_team_lead(int view_w)
{
    return SLEIGH_TEAM_FIRST + SLEIGH_TEAM_PAIRS * sleigh_team_step(view_w) + SLEIGH_TEAM_AHEAD;
}

int sleigh_team_reach(int view_w)
{
    return sleigh_team_lead(view_w) + SLEIGH_TEAM_NOSE;
}
