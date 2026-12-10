/*
 * level_lake.[ch] - What makes a level Glimmer Lake (see level_lake.h).
 */
#include "world/level_lake.h"

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "core/tuning.h"
#include "items/icy_sword.h"
#include "world/level_builder.h"
#include "world/level_floaters.h"

int lake_freeze_floor(TileMap *map)
{
    int iced = 0;
    for (int col = 0; col < map->cols; col++) {
        for (int row = 0; row < map->rows; row++) {
            if (tilemap_is_solid(map, col, row)) {
                if (tilemap_get(map, col, row) == TILE_GROUND) {
                    tilemap_set(map, col, row, TILE_ICE);
                    iced++;
                }
                break;
            }
        }
    }
    return iced;
}

void carve_lake(Level *level, const LevelParams *p, uint32_t seed)
{
    (void)lake_freeze_floor(&level->map);
    /* Stones and presents float over the ice in clusters (before the things that need open ice are placed). */
    (void)lake_place_floaters(&level->map, seed, SPAWN_COL + LAKE_FLOATER_MARGIN_COLS, level->goal_col - LAKE_FLOATER_MARGIN_COLS,
                              LAKE_FLOATER_MAX_PERCENT);
    /* Gulls cruise the sky along the whole level (a stream of their own). */
    (void)gulls_place(&level->gulls, seed, SPAWN_COL + GULL_START_MARGIN_COLS, level->goal_col - GULL_END_MARGIN_COLS);
    (void)sealions_place(&level->sealions, &level->map, seed, SPAWN_COL + SEALION_START_MARGIN_COLS, level->goal_col - SEALION_END_MARGIN_COLS);
    /* The penguins of the Frozen Forest (the very same ones) walk the ice too, half as many as there. */
    (void)penguins_place(&level->penguins, &level->map, seed, SPAWN_COL + PENGUIN_START_MARGIN_COLS,
                         level->goal_col - PENGUIN_END_MARGIN_COLS, LAKE_PENGUIN_GAP_PERCENT);
    /* The Icy Sword lies on open floor ICY_SWORD_FIRST_SHARE..ICY_SWORD_LAST_SHARE of the way through. */
    (void)icy_sword_place(&level->canes, &level->map, seed, (int)((float)p->length_cols * ICY_SWORD_FIRST_SHARE),
                          (int)((float)p->length_cols * ICY_SWORD_LAST_SHARE));
}
