#include "world/unlocks.h"

/* Where the game ends (world/finale.h). */
#define LAST_STAGE_KEY "cold-cemetery"

bool game_beaten(const StageList *stages, const Progress *progress)
{
    return progress_cleared(progress, stage_find(stages, LAST_STAGE_KEY));
}
