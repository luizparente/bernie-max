/*
 * falls_props.c - The Fishing Camp's furniture (see falls_props.h).
 */
#include "world/falls_props.h"

#include <stddef.h>

#include "core/config.h"
#include "core/rng.h"
#include "core/tuning.h"
#include "npc/bone_ground.h"

#define PROP_STREAM 0x9F0A5C11u

static const FallsPropKind k_order[] = { FPROP_HUT, FPROP_CRATES, FPROP_RACK, FPROP_BARREL, FPROP_LAMP, FPROP_HUT, FPROP_BARREL, FPROP_RACK, FPROP_CRATES, FPROP_LAMP };
#define ORDER_COUNT ((int)(sizeof k_order / sizeof k_order[0]))

void falls_props_clear(FallsPropField *props)
{
    if (props != NULL) {
        *props = (FallsPropField){ 0 };
    }
}

bool falls_props_add(FallsPropField *props, FallsPropKind kind, float x, float floor_y)
{
    if (props == NULL || kind < 0 || kind >= FPROP_KIND_COUNT) {
        return false;
    }
    for (int i = 0; i < MAX_FALLS_PROPS; i++) {
        if (!props->items[i].active) {
            props->items[i] = (FallsProp){ true, kind, x, floor_y };
            return true;
        }
    }
    return false;
}

int falls_prop_cols(FallsPropKind kind)
{
    static const int k_cols[FPROP_KIND_COUNT] = { 5, 4, 3, 2, 2 };
    return kind >= 0 && kind < FPROP_KIND_COUNT ? k_cols[kind] : 1;
}

/* The row of the floor if columns `col`..`col + cols - 1` are all firm and level with `air_rows` of open air, else -1. */
static int flat_run(const TileMap *map, int col, int cols, int air_rows)
{
    int row0 = -1;
    for (int c = col; c < col + cols; c++) {
        int row;
        if (!bone_walk_spot(map, c, air_rows, &row) || (row0 >= 0 && row != row0)) {
            return -1;
        }
        row0 = row;
    }
    return row0;
}

int falls_props_place(FallsPropField *props, const TileMap *map, uint32_t seed, int first_col, int last_col, int avoid_col, int avoid_cols)
{
    falls_props_clear(props);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ PROP_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, FALLS_PROP_GAP_MIN_COLS);
    int next = 0;
    while (col <= last_col && placed < MAX_FALLS_PROPS) {
        const FallsPropKind kind = k_order[next % ORDER_COUNT];
        const int cols = falls_prop_cols(kind);
        const bool clear_of_sled = col + cols < avoid_col - avoid_cols || col > avoid_col + avoid_cols;
        const int row = clear_of_sled ? flat_run(map, col, cols, kind == FPROP_HUT ? FALLS_HUT_AIR_ROWS : FALLS_PROP_AIR_ROWS) : -1;
        if (row < 0) {
            col++;
            continue;
        }
        (void)falls_props_add(props, kind, ((float)col + (float)cols / 2.0f) * (float)TILE_SIZE, (float)(row * TILE_SIZE));
        placed++;
        next++;
        col += cols + rng_range(&rng, FALLS_PROP_GAP_MIN_COLS, FALLS_PROP_GAP_MAX_COLS);
    }
    return placed;
}

int falls_props_count(const FallsPropField *props)
{
    int count = 0;
    for (int i = 0; props != NULL && i < MAX_FALLS_PROPS; i++) {
        count += props->items[i].active ? 1 : 0;
    }
    return count;
}
