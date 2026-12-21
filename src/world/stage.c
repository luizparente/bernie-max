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
    { "frozen-forest",       "FROZEN FOREST",       0.50f, false, LEVEL_THEME_FOREST },
    { "ember-caverns",       "EMBER CAVERNS",       0.50f, false, LEVEL_THEME_CAVE },
    { "glimmer-lake",        "GLIMMER LAKE",        0.50f, false, LEVEL_THEME_LAKE },
    { "aurora-ridge",        "AURORA RIDGE",        0.50f, false, LEVEL_THEME_SKY },
    { "gingerbread-village", "GINGERBREAD VILLAGE", 0.50f, false, LEVEL_THEME_VILLAGE },
    { "elf-workshop",        "ELF WORKSHOP",        0.50f, false, LEVEL_THEME_WORKSHOP },
    { "blizzard-pass",       "BLIZZARD PASS",       0.50f, false, LEVEL_THEME_PASS },
    { "abandoned-mine",      "ABANDONED MINE",      0.50f, false, LEVEL_THEME_MINE },     /* the user, 2026-12-18: the next stage after Blizzard Pass, so it takes the eighth place */
    { "icebound-wreck",      "ICEBOUND WRECK",      0.50f, false, LEVEL_THEME_WRECK },
    { "glacier-slide",       "GLACIER SLIDE",       0.50f, false, LEVEL_THEME_SLIDE },
    { "reindeer-stables",    "REINDEER STABLES",    0.50f, true, LEVEL_THEME_FOREST },
    { "snow-fort",           "SNOW FORT",           0.50f, false, LEVEL_THEME_FORT },      /* built 2026-12-20; no stage chains to it yet (reindeer-stables before it is still coming_soon: the user will say where it is hooked) */
    { "frozen-falls",        "FROZEN FALLS",        0.50f, true, LEVEL_THEME_FOREST },
    { "clocktower",          "CLOCKTOWER",          0.50f, true, LEVEL_THEME_FOREST },
    { "hot-springs",         "HOT SPRINGS",         0.50f, true, LEVEL_THEME_FOREST },
    { "snow-queens-halls",   "SNOW QUEEN'S HALLS",  0.50f, true, LEVEL_THEME_FOREST },
    { "cloud-run",           "CLOUD RUN",           0.50f, true, LEVEL_THEME_FOREST },
    { "midnight-churchyard", "MIDNIGHT CHURCHYARD", 0.50f, true, LEVEL_THEME_FOREST },
    { "krampus-keep",        "KRAMPUS KEEP",        0.50f, true, LEVEL_THEME_FOREST },
    { "santas-cell",         "SANTA'S CELL",        0.50f, true, LEVEL_THEME_FOREST },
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

const Stage *stage_next(const StageList *list, const Stage *stage)
{
    const int at = stage == NULL ? -1 : stage_find(list, stage->key);
    const Stage *next = at < 0 ? NULL : stage_at(list, at + 1);
    return next != NULL && !next->coming_soon ? next : NULL;
}

LevelParams stage_params(const Stage *stage)
{
    return level_params_for_theme(stage->theme, stage->difficulty);
}
