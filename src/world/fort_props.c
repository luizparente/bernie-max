/*
 * fort_props.[ch] - What is scattered over the Snow Fort (see fort_props.h).
 */
#include "world/fort_props.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "core/rng.h"
#include "npc/bone_ground.h"

void fort_props_clear(FortPropField *props)
{
    if (props != NULL) {
        memset(props, 0, sizeof *props);
    }
}

bool fort_props_add(FortPropField *props, FortPropKind kind, float x, float y, int variant)
{
    if (props == NULL || props->count >= MAX_FORT_PROPS) {
        return false;
    }
    props->items[props->count++] = (FortProp){ true, kind, x, y, variant };
    return true;
}

int fort_props_count(const FortPropField *props, FortPropKind kind)
{
    int count = 0;
    for (int i = 0; props != NULL && i < props->count; i++) {
        count += props->items[i].kind == kind ? 1 : 0;
    }
    return count;
}

/* A column is calm: no hazard within FORT_TORCH_CLEAR_COLS and floor under every column that near. */
static bool calm_at(const TileMap *map, int col, const int *hazard_cols, int hazard_count)
{
    for (int i = 0; i < hazard_count; i++) {
        if (abs(hazard_cols[i] - col) <= FORT_TORCH_CLEAR_COLS) {
            return false;
        }
    }
    for (int c = col - FORT_TORCH_CLEAR_COLS; c <= col + FORT_TORCH_CLEAR_COLS; c++) {
        bool brick;
        if (bone_top_row(map, c, &brick) < 0) {
            return false;
        }
    }
    return true;
}

/* True when some prop already stands within FORT_PROP_APART_COLS of x. */
static bool crowded(const FortPropField *props, float x)
{
    for (int i = 0; i < props->count; i++) {
        if (fabsf(props->items[i].x - x) < (float)(FORT_PROP_APART_COLS * TILE_SIZE)) {
            return true;
        }
    }
    return false;
}

static int scatter(FortPropField *props, const TileMap *map, uint32_t seed, FortPropKind kind, int first_col, int last_col, int gap_min, int gap_max, const int *hazard_cols, int hazard_count)
{
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ (0xF047B20Fu + (uint32_t)kind * 7919u)));
    int placed = 0;
    const int room = last_col > first_col ? last_col - first_col : 0;
    int col = first_col + rng_range(&rng, 0, gap_max < room ? gap_max : room);          /* (a one-off in a short window starts inside it) */
    while (col <= last_col) {
        int row;
        const bool good = bone_walk_spot(map, col, 1, &row) && !crowded(props, ((float)col + 0.5f) * (float)TILE_SIZE) && (kind != FORT_PROP_TORCH || calm_at(map, col, hazard_cols, hazard_count));
        if (!good) {
            col++;
            continue;
        }
        if (fort_props_add(props, kind, ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE), rng_range(&rng, 0, FORT_PROP_VARIANTS - 1))) {
            placed++;
        }
        col += rng_range(&rng, gap_min, gap_max);
    }
    return placed;
}

int fort_props_scatter(FortPropField *props, const TileMap *map, uint32_t seed, FortPropKind kind, int first_col, int last_col, int gap_min, int gap_max)
{
    return scatter(props, map, seed, kind, first_col, last_col, gap_min, gap_max, NULL, 0);
}

int fort_props_scatter_torches(FortPropField *props, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_min, int gap_max, const int *hazard_cols, int hazard_count)
{
    return scatter(props, map, seed, FORT_PROP_TORCH, first_col, last_col, gap_min, gap_max, hazard_cols, hazard_count);
}
