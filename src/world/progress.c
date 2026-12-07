#include "world/progress.h"

void progress_init(Progress *progress)
{
    progress->cleared = 0;
    progress->last_stage = -1;
}

static bool in_range(int stage)
{
    return stage >= 0 && stage < PROGRESS_MAX_STAGES;
}

bool progress_cleared(const Progress *progress, int stage)
{
    return in_range(stage) && ((progress->cleared >> stage) & 1u) != 0u;
}

void progress_clear_stage(Progress *progress, int stage)
{
    if (in_range(stage)) {
        progress->cleared |= (uint64_t)1 << stage;
        progress->last_stage = stage;
    }
}

int progress_cleared_count(const Progress *progress)
{
    int count = 0;
    for (int i = 0; i < PROGRESS_MAX_STAGES; i++) {
        count += progress_cleared(progress, i) ? 1 : 0;
    }
    return count;
}
