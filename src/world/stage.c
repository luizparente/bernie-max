#include "world/stage.h"

#include <string.h>

/*
 * The first level is the one the game has always started with: a moonlit pine
 * forest. Its difficulty is the game's default one.
 */
static const Stage k_stages[] = {
    { "frozen-forest", "FROZEN FOREST", 1u, 0.5f },
};

StageList stage_list(void)
{
    return (StageList){ k_stages, (int)(sizeof k_stages / sizeof k_stages[0]) };
}

const Stage *stage_at(const StageList *list, int index)
{
    return index >= 0 && index < list->count ? &list->stages[index] : NULL;
}

int stage_find(const StageList *list, const char *key)
{
    for (int i = 0; i < list->count; i++) {
        if (strcmp(list->stages[i].key, key) == 0) {
            return i;
        }
    }
    return -1;
}

LevelParams stage_params(const Stage *stage)
{
    return level_params_for_difficulty(stage->difficulty);
}
