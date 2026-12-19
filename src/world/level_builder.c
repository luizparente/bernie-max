/*
 * level_builder.[ch] - What the level generator builds with: the Builder (map,
 *   parameters, its own random stream, the column it has reached) and the layout
 *   constants every part of the generator shares.
 */
#include "world/level_builder.h"

#include "core/config.h"
#include "core/mathutil.h"

int surface_row(const Builder *b)
{
    return BASE_SURFACE_ROW - b->elevation;
}

void put_ground_column(Builder *b, int col)
{
    for (int row = surface_row(b); row < LEVEL_ROWS; row++) {
        tilemap_set(b->map, col, row, TILE_GROUND);
    }
}

void emit_slabs(Builder *b, int cols, TileType tile, int width, int gap_min, int gap_max, int jump_loss)
{
    const int row = surface_row(b);
    const int widest = mini(gap_max, level_limit_pit_cols() - jump_loss);
    int pos = 0;
    while (cols - pos > widest) {
        const int room = cols - pos - width;
        const int most = mini(widest, room);
        int gap = rng_range(&b->rng, mini(gap_min, most), most);
        if (room - gap == 1) {
            gap += gap < most ? 1 : -1;
        }
        for (int i = 0; i < width; i++) {
            tilemap_set(b->map, b->col + pos + gap + i, row, tile);
        }
        pos += gap + width;
    }
}
