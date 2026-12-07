#include "world/tree.h"

#include <string.h>

#include "core/config.h"
#include "core/rng.h"

void trees_clear(TreeField *trees)
{
    memset(trees, 0, sizeof *trees);
}

static int clamp_size(int size)
{
    return size < 0 ? 0 : (size >= TREE_SIZES ? TREE_SIZES - 1 : size);
}

int tree_height(int size)
{
    size = clamp_size(size);
    return (int)(TREE_MIN_HEIGHT + (TREE_MAX_HEIGHT - TREE_MIN_HEIGHT) *
                                       (float)size / (float)(TREE_SIZES - 1) +
                 0.5f);
}

int tree_width(int size)
{
    /* Odd, so the trunk and the tip sit on one middle pixel. */
    const int width = (int)((float)tree_height(size) * TREE_WIDTH_RATIO);
    return width % 2 == 0 ? width + 1 : width;
}

bool trees_add(TreeField *trees, Vec2 base, int size, int look, bool mirrored,
               bool in_front)
{
    for (int i = 0; i < MAX_TREES; i++) {
        if (!trees->items[i].active) {
            trees->items[i] = (Tree){ true, base, clamp_size(size),
                                      look < 0 ? 0 : (look >= TREE_LOOKS
                                                          ? TREE_LOOKS - 1 : look),
                                      mirrored, in_front };
            return true;
        }
    }
    return false;
}

int trees_count(const TreeField *trees)
{
    int count = 0;
    for (int i = 0; i < MAX_TREES; i++) {
        count += trees->items[i].active ? 1 : 0;
    }
    return count;
}

/* The first ground row of column `col`, or -1 if it has no snowy ground. */
static int snowy_surface_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_get(map, col, row) == TILE_GROUND) {
            return tilemap_is_snowy(map, col, row) ? row : -1;
        }
        if (tile_type_is_solid(tilemap_get(map, col, row))) {
            return -1;      /* a block or bar sits on top of the ground */
        }
    }
    return -1;
}

/* Flat snowy ground three wide, open air above as high as `height`. */
static bool spot_is_good(const TileMap *map, int col, int height, int *surface)
{
    const int row = snowy_surface_row(map, col);
    if (row < 0 || snowy_surface_row(map, col - 1) != row ||
        snowy_surface_row(map, col + 1) != row) {
        return false;
    }
    const int air_rows = (height + TILE_SIZE - 1) / TILE_SIZE;
    for (int dc = -1; dc <= 1; dc++) {
        for (int up = 1; up <= air_rows; up++) {
            if (row - up < 0 ||             /* the screen top is a ceiling */
                tilemap_get(map, col + dc, row - up) != TILE_EMPTY) {
                return false;
            }
        }
    }
    *surface = row;
    return true;
}

int trees_place(TreeField *trees, const TileMap *map, uint32_t seed,
                int first_col, int last_col)
{
    trees_clear(trees);

    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0x7BEE5EEDu));
    /* Some levels are woodier than others. */
    const float density = rng_float(&rng, TREE_DENSITY_MIN, TREE_DENSITY_MAX);
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, TREE_GAP_MIN_COLS);

    while (col <= last_col && placed < MAX_TREES) {
        /* Its size is drawn first: a tall one needs more clear air. */
        const int size = rng_range(&rng, 0, TREE_SIZES - 1);
        int row;
        if (!spot_is_good(map, col, tree_height(size), &row)) {
            col++;
            continue;
        }
        const Vec2 base = { ((float)col + 0.5f) * (float)TILE_SIZE +
                                rng_float(&rng, -4.0f, 4.0f),
                            (float)(row * TILE_SIZE) };
        const int look = rng_range(&rng, 0, TREE_LOOKS - 1);
        const bool mirrored = rng_percent(&rng, 50);
        const bool in_front = rng_percent(&rng, TREE_FRONT_PERCENT);
        if (trees_add(trees, base, size, look, mirrored, in_front)) {
            placed++;
        }
        if (rng_percent(&rng, TREE_CLUSTER_PERCENT)) {
            col += rng_range(&rng, TREE_CLUSTER_MIN_COLS, TREE_CLUSTER_MAX_COLS);
        } else {
            col += (int)((float)rng_range(&rng, TREE_GAP_MIN_COLS,
                                          TREE_GAP_MAX_COLS) * density);
        }
    }
    return placed;
}
