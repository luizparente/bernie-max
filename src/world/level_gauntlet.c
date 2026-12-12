/*
 * level_gauntlet.c - The Elf Workshop's last stretch (see level_gauntlet.h).
 */
#include "world/level_gauntlet.h"

#include "core/config.h"
#include "core/rng.h"
#include "core/tuning.h"

#define GAUNTLET_STREAM 0x6A17E71Du

/* The row of the belt's surface in `col`, or -1 where there is no belt. */
static int belt_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_get(map, col, row) == TILE_BELT) {
            return row;
        }
    }
    return -1;
}

int level_gauntlet(Level *level, uint32_t seed)
{
    const int first = level->workshop.layout.exit_first + WORKSHOP_GAUNTLET_FROM_COLS;
    const int last = level->goal_col - WORKSHOP_GAUNTLET_POLE_COLS;
    const int row = belt_row(&level->map, first);
    if (level->workshop.layout.exit_first <= 0 || row < 0 || last <= first) {
        return 0;
    }
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ GAUNTLET_STREAM));
    const int left_px = first * TILE_SIZE;
    const int right_px = (last + 1) * TILE_SIZE - 1;
    int placed = 0;
    for (int i = 0; i < WORKSHOP_GAUNTLET_SOLDIERS; i++) {
        const float x = (float)rng_range(&rng, left_px, right_px);                                    /* anywhere along the belt */
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        const int coat = rng_range(&rng, 0, TRUNDLER_COATS - 1);
        if (trundlers_add_parade(&level->workshop.trundlers, (Vec2){ .x = x, .y = (float)(row * TILE_SIZE) }, facing, coat)) {
            placed++;
        }
    }
    const float rail = (float)((level->workshop.layout.exit_first + WORKSHOP_GAUNTLET_TRAIN_COLS) * TILE_SIZE);
    (void)chuggers_add(&level->workshop.chuggers, rail, (float)(row * TILE_SIZE), FACING_LEFT, seed ^ GAUNTLET_STREAM);
    return placed;
}
