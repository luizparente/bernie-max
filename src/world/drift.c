/*
 * drift.[ch] - Deep snow drifts on Blizzard Pass (see drift.h).
 */
#include "world/drift.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/rng.h"
#include "npc/bone_ground.h"

#define DRIFT_STREAM 0xD21F7ED5u

void drifts_clear(DriftField *drifts)
{
    memset(drifts, 0, sizeof *drifts);
}

bool drifts_add(DriftField *drifts, int col, int cols, int row, int variant)
{
    for (int i = 0; i < MAX_DRIFTS; i++) {
        if (!drifts->items[i].active) {
            drifts->items[i] = (Drift){ true, col, cols, row, variant };
            return true;
        }
    }
    return false;
}

int drifts_place(DriftField *drifts, const TileMap *map, uint32_t seed, int first_col, int last_col)
{
    drifts_clear(drifts);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ DRIFT_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, DRIFT_GAP_MIN_COLS);
    while (col + DRIFT_MAX_COLS <= last_col && placed < MAX_DRIFTS) {
        const int cols = rng_range(&rng, DRIFT_MIN_COLS, DRIFT_MAX_COLS);
        bool brick;
        const int row = bone_top_row(map, col, &brick);
        bool flat = row >= 0 && !brick;
        for (int dc = 1; dc < cols + DRIFT_RUNUP_COLS && flat; dc++) {
            flat = bone_top_row(map, col + dc, &brick) == row && !brick;
        }
        if (flat && drifts_add(drifts, col, cols, row, rng_range(&rng, 0, 2))) {
            placed++;
            col += cols + rng_range(&rng, DRIFT_GAP_MIN_COLS, DRIFT_GAP_MAX_COLS);
        } else {
            col++;
        }
    }
    return placed;
}

bool drifts_at(const DriftField *drifts, float x)
{
    const int col = (int)floorf(x / (float)TILE_SIZE);
    for (int i = 0; i < MAX_DRIFTS; i++) {
        const Drift *drift = &drifts->items[i];
        if (drift->active && col >= drift->col && col < drift->col + drift->cols) {
            return true;
        }
    }
    return false;
}

int drifts_count(const DriftField *drifts)
{
    int count = 0;
    for (int i = 0; i < MAX_DRIFTS; i++) {
        count += drifts->items[i].active ? 1 : 0;
    }
    return count;
}
