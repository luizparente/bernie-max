/*
 * level_fort_pockets.[ch] - The Snow Fort's hidden coin pockets (see level_fort_pockets.h).
 */
#include "world/level_fort_pockets.h"

#include <stddef.h>

#include "core/rng.h"
#include "npc/bone_ground.h"

/* Is the floor under the two columns he approaches over and under columns `col`..`col + FORT_POCKET_COLS - 1` all ground at one row (a step in front would put the cracked wall above his dash), with FORT_POCKET_ROWS + 2 rows of open air over every one? The row is written to `row`. */
static bool flat_for_a_pocket(const TileMap *map, int col, int *row)
{
    int first = -1;
    for (int c = col - 2; c < col + FORT_POCKET_COLS; c++) {
        bool brick;
        const int top = bone_top_row(map, c, &brick);
        if (top < 0 || brick || tilemap_get(map, c, top) != TILE_GROUND || (first >= 0 && top != first)) {
            return false;
        }
        first = top;
        for (int up = 1; up <= FORT_POCKET_ROWS + 2; up++) {
            if (tilemap_get(map, c, top - up) != TILE_EMPTY) {
                return false;
            }
        }
    }
    *row = first;
    return true;
}

/* The block: a roof of brick over six columns, the cracked wall in the first, the hollow behind it (two columns to stand in), two boxes of coins and the hollow's far wall. */
static void build(TileMap *map, int col, int row)
{
    for (int c = 0; c < FORT_POCKET_COLS; c++) {
        tilemap_set(map, col + c, row - 3, TILE_BRICK);                      /* the roof */
    }
    for (int dr = 1; dr <= 2; dr++) {
        tilemap_set(map, col, row - dr, TILE_CRACKED);                       /* the wall that gives under the shield's dash... */
        tilemap_set(map, col + FORT_POCKET_COLS - 1, row - dr, TILE_BRICK);  /* ...and the hollow's far wall */
    }
    tilemap_set(map, col - 2, row - 1, TILE_BRICK);                          /* a one-row step two columns before it: without the shield he climbs it and jumps up onto the roof (two rows from the step) */
    tilemap_set(map, col + 3, row - 1, TILE_PRESENT);                        /* the boxes of coins: he punches them from the open columns beside them */
    tilemap_set(map, col + 4, row - 1, TILE_PRESENT);
}

int fort_pockets_place(Level *level, uint32_t seed, int *cols)
{
    const FortLayout *lay = &level->fort.layout;
    /* After the shield's rack, and nowhere near the stair; then the battlements; then the ward. */
    const int windows[FORT_COIN_POCKETS][2] = {
        { lay->shield_col + FORT_POCKET_COLS, lay->stair_first - 2 * FORT_POCKET_COLS },
        { lay->battlement_first + FORT_POCKET_COLS, lay->keep_first - 2 * FORT_POCKET_COLS },
        { lay->keep_first + FORT_POCKET_COLS, lay->keep_tier_first[0] - 2 * FORT_POCKET_COLS },
    };
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0xC0124B0Cu));
    int placed = 0;
    for (int w = 0; w < FORT_COIN_POCKETS; w++) {
        const int lo = windows[w][0];
        const int hi = windows[w][1];
        if (hi <= lo || lay->shield_col <= 0) {
            continue;
        }
        const int start = lo + rng_range(&rng, 0, (hi - lo) / 2);
        for (int col = start; col <= hi; col++) {
            int row;
            if (flat_for_a_pocket(&level->map, col, &row)) {
                build(&level->map, col, row);
                if (cols != NULL) {
                    cols[placed] = col;
                }
                placed++;
                break;
            }
        }
    }
    return placed;
}
