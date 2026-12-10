/*
 * icy_sword.[ch] - The Icy Sword (see icy_sword.h).
 */
#include "items/icy_sword.h"

#include "core/config.h"
#include "core/rng.h"
#include "core/tuning.h"

#define SWORD_AIR_ROWS 4

bool cane_is_icy(const Cane *cane)
{
    return cane->hits_left >= ICY_SWORD_HITS;
}

/* The surface row of a column that is ice or snow with nothing standing on it, or -1. */
static int floor_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        const TileType tile = tilemap_get(map, col, row);
        if (tile == TILE_ICE || tile == TILE_GROUND) {
            return row;
        }
        if (tilemap_is_solid(map, col, row)) {
            return -1;                      /* a block, a rock or thin ice */
        }
    }
    return -1;
}

static bool good_spot(const TileMap *map, int col, int *row)
{
    const int here = floor_row(map, col);
    if (here < 0 || floor_row(map, col - 1) != here || floor_row(map, col + 1) != here) {
        return false;
    }
    for (int dc = -1; dc <= 1; dc++) {
        for (int up = 1; up <= SWORD_AIR_ROWS; up++) {
            if (here - up < 0 || tilemap_get(map, col + dc, here - up) != TILE_EMPTY) {
                return false;
            }
        }
    }
    *row = here;
    return true;
}

bool icy_sword_place(CaneField *canes, const TileMap *map, uint32_t seed, int first_col, int last_col)
{
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0x1CE5B0DDu));
    const int span = last_col - first_col + 1;
    const int start = first_col + rng_range(&rng, 0, span - 1);
    for (int i = 0; i < span; i++) {
        const int col = first_col + (start - first_col + i) % span;
        int row;
        if (good_spot(map, col, &row)) {
            const Vec2 base = { ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) };
            return canes_plant(canes, base, rng_percent(&rng, 50), 0.0f, ICY_SWORD_HITS, -1) >= 0;
        }
    }
    return false;
}
