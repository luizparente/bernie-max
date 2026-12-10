/*
 * level_cave.[ch] - What makes a level a cave: the roof of rock over all of it.
 */
#include "world/level_cave.h"

#include "core/config.h"
#include "core/tuning.h"
#include "world/level_builder.h"

/* The rock over the whole level: CAVE_ROOF_ROWS rows from the top of the screen. */
static void put_roof(TileMap *map)
{
    for (int col = 0; col < map->cols; col++) {
        for (int row = 0; row < CAVE_ROOF_ROWS; row++) {
            tilemap_set(map, col, row, TILE_ROCK);
        }
    }
}

void carve_cave(Level *level, const LevelParams *p, uint32_t seed)
{
    /* The Fire Lantern lies on flat floor between LANTERN_FIRST_SHARE and LANTERN_LAST_SHARE of the way through. */
    (void)fire_lantern_pickup_place(&level->lantern, &level->map, seed,
                                 (int)((float)p->length_cols * LANTERN_FIRST_SHARE),
                                 (int)((float)p->length_cols * LANTERN_LAST_SHARE));
    /* Worms walk the floor where penguins would (the same placing rules, so the same guarantees for the bot). */
    (void)penguins_place(&level->penguins, &level->map, seed, SPAWN_COL + PENGUIN_START_MARGIN_COLS,
                         level->goal_col - PENGUIN_END_MARGIN_COLS, 100);
    penguins_make_worms(&level->penguins, seed);
    /* Worms lie in the floor, bats hang from the roof (what the roof will be: its lower edge). */
    (void)burrowers_place(&level->burrowers, &level->map, seed, SPAWN_COL + BURROWER_START_MARGIN_COLS,
                          level->goal_col - BURROWER_END_MARGIN_COLS, &level->penguins);
    (void)bats_place(&level->bats, seed, SPAWN_COL + BAT_START_MARGIN_COLS, level->goal_col - BAT_END_MARGIN_COLS,
                     (float)(CAVE_ROOF_ROWS * TILE_SIZE));
    put_roof(&level->map);
}
