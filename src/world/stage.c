#include "world/stage.h"

#include <string.h>

/*
 * The first level is the one the game has always started with: a moonlit pine
 * forest. Its difficulty is the game's default one. The other nineteen are the
 * planned stages (README, "Planned stages"), in the order they are numbered on
 * the map: names and keys are final, their difficulties are
 * placeholders until each is built, one at a time.
 */
static const Stage k_stages[] = {
    { "frozen-forest",       "FROZEN FOREST",       0.50f, false },
    { "crystal-cave",        "CRYSTAL CAVE",        0.50f, true },
    { "frozen-lake",         "FROZEN LAKE",         0.50f, true },
    { "gingerbread-village", "GINGERBREAD VILLAGE", 0.50f, true },
    { "blizzard-pass",       "BLIZZARD PASS",       0.50f, true },
    { "elf-workshop",        "ELF WORKSHOP",        0.50f, true },
    { "aurora-ridge",        "AURORA RIDGE",        0.50f, true },
    { "icebound-wreck",      "ICEBOUND WRECK",      0.50f, true },
    { "abandoned-mine",      "ABANDONED MINE",      0.50f, true },
    { "glacier-slide",       "GLACIER SLIDE",       0.50f, true },
    { "reindeer-stables",    "REINDEER STABLES",    0.50f, true },
    { "snow-fort",           "SNOW FORT",           0.50f, true },
    { "frozen-falls",        "FROZEN FALLS",        0.50f, true },
    { "clocktower",          "CLOCKTOWER",          0.50f, true },
    { "hot-springs",         "HOT SPRINGS",         0.50f, true },
    { "snow-queens-halls",   "SNOW QUEEN'S HALLS",  0.50f, true },
    { "cloud-run",           "CLOUD RUN",           0.50f, true },
    { "midnight-churchyard", "MIDNIGHT CHURCHYARD", 0.50f, true },
    { "krampus-keep",        "KRAMPUS KEEP",        0.50f, true },
    { "santas-cell",         "SANTA'S CELL",        0.50f, true },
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
