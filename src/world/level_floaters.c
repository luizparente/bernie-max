/*
 * level_floaters.[ch] - The lake's floating stones and presents (see level_floaters.h).
 */
#include "world/level_floaters.h"

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "core/tuning.h"
#include "world/level_builder.h"

#define FLOATER_SEED 0xF10A7E75u        /* the stream they are laid from */

#define SLAB_PRESENT_PERCENT 28         /* of the stones of a thin slab are presents (never its two end stones) */
#define OVERHEAD_PERCENT 24             /* of the clusters are a row hung overhead, not a staircase */
#define OVERHEAD_MIN_COLS 2
#define OVERHEAD_MAX_COLS 5
#define OVERHEAD_ROWS_ABOVE 3           /* its stones are this many tiles over the ice: a standing Bernie walks under, a jump bumps it */
#define CLUSTER_MAX_SLABS 5
#define MAX_TIER 4                      /* the highest slab: 4 x LAKE_TIER_ROWS tiles over the ice, reached by the steps below it */
#define THIN_SLAB_MIN_COLS 3
#define THIN_SLAB_MAX_COLS 5

/* The row of the ice surface in `col` (the first solid row), or -1 when it is not ice (a hole, nothing). Thin ice counts: half the lake cracks, and the stones float over it all the same. */
static int ice_row(const TileMap *map, int col)
{
    if (col < 0 || col >= map->cols) {
        return -1;
    }
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_is_solid(map, col, row)) {
            const TileType tile = tilemap_get(map, col, row);
            return tile == TILE_ICE || tile == TILE_THIN_ICE ? row : -1;
        }
    }
    return -1;
}

/* Is every column of [col, col + cols) flat ice, all at one height, with nothing over it yet? */
static bool free_ice(const TileMap *map, int col, int cols, int row)
{
    for (int c = col; c < col + cols; c++) {
        if (ice_row(map, c) != row) {
            return false;
        }
    }
    return true;
}

/* A slab of `rows` rows with its top `tier` tiers up, from `col`, `cols` wide: stone, and presents among the stones of a thin one. */
static void lay_slab(TileMap *map, Rng *rng, int col, int cols, int floor_row, int tier)
{
    const int rows = tier == 2 ? BIG_ROCK_ROWS : 1;
    const int top = floor_row - tier * LAKE_TIER_ROWS;
    for (int c = col; c < col + cols; c++) {
        const bool interior = c > col && c < col + cols - 1;
        const bool present = tier != 2 && interior && rng_percent(rng, SLAB_PRESENT_PERCENT);
        for (int r = 0; r < rows; r++) {
            tilemap_set(map, c, top + r, present ? TILE_PRESENT : TILE_BRICK);
        }
    }
}

static int slab_width(Rng *rng, int tier)
{
    return tier == 2 ? rng_range(rng, BIG_ROCK_MIN_COLS, BIG_ROCK_MAX_COLS) : rng_range(rng, THIN_SLAB_MIN_COLS, THIN_SLAB_MAX_COLS);
}

/* A row of stones and presents hung over the ice, with at least one present to bump open. Returns its width. */
static int lay_overhead(TileMap *map, Rng *rng, int col, int floor_row)
{
    const int cols = rng_range(rng, OVERHEAD_MIN_COLS, OVERHEAD_MAX_COLS);
    bool has_present = false;
    for (int i = 0; i < cols; i++) {
        const bool present = rng_percent(rng, 50) || (i == cols - 1 && !has_present);
        has_present = has_present || present;
        tilemap_set(map, col + i, floor_row - OVERHEAD_ROWS_ABOVE, present ? TILE_PRESENT : TILE_BRICK);
    }
    return cols;
}

/* One staircase of slabs from `col`: returns how many columns it takes (0 when the ice there is not free). */
static int lay_staircase(TileMap *map, Rng *rng, int col, int floor_row, int room)
{
    int tier = 1;                                   /* always from the first tier: the ice to it is one jump */
    int at = col;
    const int slabs = rng_range(rng, 2, CLUSTER_MAX_SLABS);
    for (int i = 0; i < slabs; i++) {
        const int cols = slab_width(rng, tier);
        if (at + cols - col > room || !free_ice(map, at, cols, floor_row)) {
            break;
        }
        lay_slab(map, rng, at, cols, floor_row, tier);
        at += cols;
        tier = clampi(tier + (rng_percent(rng, 55) ? 1 : -1), 1, MAX_TIER);      /* at most ONE tier up from the slab beside it: every height has the one under it */
    }
    return at - col;
}

int lake_place_floaters(TileMap *map, uint32_t seed, int first_col, int last_col, int max_percent)
{
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ FLOATER_SEED));
    const int budget = map->cols * clampi(max_percent, 0, 100) / 100;
    const int target = mini(budget, map->cols * LAKE_FLOATER_TARGET_PERCENT / 100);
    int covered = 0;
    int col = first_col + rng_range(&rng, 0, LAKE_FLOATER_GAP_MIN_COLS);
    while (col <= last_col && covered < target) {
        const int row = ice_row(map, col);
        int taken = 0;
        if (row >= 0) {
            const int room = mini(budget - covered, last_col - col + 1);
            if (rng_percent(&rng, OVERHEAD_PERCENT)) {
                if (room >= OVERHEAD_MAX_COLS && free_ice(map, col, OVERHEAD_MAX_COLS, row)) {
                    taken = lay_overhead(map, &rng, col, row);
                }
            } else {
                taken = lay_staircase(map, &rng, col, row, room);
            }
        }
        covered += taken;
        col += taken + rng_range(&rng, LAKE_FLOATER_GAP_MIN_COLS, LAKE_FLOATER_GAP_MAX_COLS);
    }
    return covered;
}
