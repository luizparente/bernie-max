/*
 * tinsel.c - The Elf Workshop's tangled tinsel (see tinsel.h).
 */
#include "world/tinsel.h"

#include <string.h>

#include "core/config.h"
#include "core/rng.h"

#define TINSEL_STREAM 0x71A5E111u
#define TINSEL_SWAY_SECONDS 2.0f

void tinsels_clear(TinselField *tinsels)
{
    memset(tinsels, 0, sizeof *tinsels);
}

bool tinsels_add(TinselField *tinsels, int first_col, int cols)
{
    for (int i = 0; i < MAX_TINSELS; i++) {
        if (!tinsels->items[i].active) {
            tinsels->items[i] = (Tinsel){ .active = true, .first_col = first_col, .cols = cols, .sway = TINSEL_SWAY_SECONDS };
            return true;
        }
    }
    return false;
}

/* The floor under `col` is plain level ground or belt at `row` with nothing at all (no shelf, no ladder, no wall) from the top of the level to it. */
static bool open_column(const TileMap *map, int col, int row)
{
    for (int r = 0; r < row; r++) {
        if (tilemap_get(map, col, r) != TILE_EMPTY) {
            return false;
        }
    }
    const TileType floor = tilemap_get(map, col, row);
    return floor == TILE_GROUND || floor == TILE_BELT;
}

int tinsels_place(TinselField *tinsels, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ TINSEL_STREAM));
    const int row = 12;                                         /* the level's floor: curtains hang only over the plain floor */
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, TINSEL_GAP_MIN_COLS / 2);
    while (col <= last_col && placed < MAX_TINSELS) {
        const int cols = rng_range(&rng, TINSEL_COLS_MIN, TINSEL_COLS_MAX);
        bool good = col + cols <= last_col;
        for (int dc = -1; dc <= cols && good; dc++) {           /* (a column more each side: the pit's edge is not under it) */
            good = open_column(map, col + dc, row);
        }
        if (!good) {
            col++;
            continue;
        }
        if (tinsels_add(tinsels, col, cols)) {
            placed++;
        }
        col += cols + rng_range(&rng, TINSEL_GAP_MIN_COLS, TINSEL_GAP_MAX_COLS) * gap_percent / 100;
    }
    return placed;
}

Rect tinsel_rect(const Tinsel *tinsel)
{
    return (Rect){ (float)(tinsel->first_col * TILE_SIZE), 0.0f, (float)(tinsel->cols * TILE_SIZE), (float)(TINSEL_ROWS * TILE_SIZE) };
}

bool tinsels_update(TinselField *tinsels, Rect body)
{
    bool in = false;
    for (int i = 0; i < MAX_TINSELS; i++) {
        Tinsel *tinsel = &tinsels->items[i];
        tinsel->events = 0;
        if (!tinsel->active) {
            continue;
        }
        const bool touching = rect_overlaps(tinsel_rect(tinsel), body);
        if (touching && !tinsel->tangled) {
            tinsel->events |= TINSEL_EVENT_TANGLE;
        }
        tinsel->sway = touching ? 0.0f : tinsel->sway + TICK_DT;
        tinsel->tangled = touching;
        in = in || touching;
    }
    return in;
}

int tinsels_count(const TinselField *tinsels)
{
    int count = 0;
    for (int i = 0; i < MAX_TINSELS; i++) {
        count += tinsels->items[i].active ? 1 : 0;
    }
    return count;
}
