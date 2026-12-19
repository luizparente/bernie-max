/*
 * mine_lamp.c - The lamps of Abandoned Mine (see mine_lamp.h).
 */
#include "world/mine_lamp.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/rng.h"

#define MINE_LAMP_STREAM 0x1A3B5AA1u

void mine_lamps_clear(MineLampField *lamps)
{
    memset(lamps, 0, sizeof *lamps);
}

float mine_lamp_flame_y(int floor_row)
{
    return fmaxf((float)(floor_row * TILE_SIZE) - MINE_LAMP_HANG_PX, (float)(CAVE_ROOF_ROWS * TILE_SIZE) + MINE_LAMP_MIN_DROP_PX);
}

bool mine_lamps_add(MineLampField *lamps, int col, int floor_row, float phase)
{
    for (int i = 0; i < MAX_MINE_LAMPS; i++) {
        if (!lamps->items[i].active) {
            const float y = mine_lamp_flame_y(floor_row);
            lamps->items[i] = (MineLamp){ .active = true, .pos = { ((float)col + 0.5f) * (float)TILE_SIZE, y }, .chain = y - (float)(CAVE_ROOF_ROWS * TILE_SIZE), .phase = phase };
            return true;
        }
    }
    return false;
}

/* The row of the floor's surface in `col` (its topmost solid tile under the roof), or -1 where there is none. */
static int floor_row(const TileMap *map, int col)
{
    for (int row = CAVE_ROOF_ROWS; row < map->rows; row++) {
        if (tilemap_is_solid(map, col, row)) {
            return row;
        }
    }
    return -1;
}

int mine_lamps_place(MineLampField *lamps, const TileMap *map, uint32_t seed, int first_col, int last_col)
{
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ MINE_LAMP_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, MINE_LAMP_GAP_MIN_COLS / 2);
    while (col <= last_col) {
        const int row = floor_row(map, col);
        const bool flat = row >= 0 && floor_row(map, col - 1) == row && floor_row(map, col + 1) == row;
        if (!flat) {
            col++;
            continue;
        }
        const float phase = rng_float(&rng, 0.0f, 6.0f);
        if (mine_lamps_add(lamps, col, row, phase)) {
            placed++;
        }
        col += rng_range(&rng, MINE_LAMP_GAP_MIN_COLS, MINE_LAMP_GAP_MAX_COLS);
    }
    return placed;
}

int mine_lamps_count(const MineLampField *lamps)
{
    int count = 0;
    for (int i = 0; i < MAX_MINE_LAMPS; i++) {
        count += lamps->items[i].active ? 1 : 0;
    }
    return count;
}

float mine_lamp_flicker(const MineLamp *lamp, float time)
{
    const float t = time + lamp->phase;
    return 0.925f + 0.045f * sinf(t * 9.0f) + 0.03f * sinf(t * 23.0f + 1.3f);
}
